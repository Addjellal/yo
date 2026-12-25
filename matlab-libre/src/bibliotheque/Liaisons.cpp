// Liaisons.cpp — les liaisons par octets : TCP/IP (tcpclient, tcpserver) et
// port série (serialport).
//
// Ces fonctions internes ne connaissent que des octets ; les classes
// tcpclient.m, tcpserver.m et serialport.m en font des nombres, des lignes
// et des chaînes. Une liaison est désignée par un numéro. Elle se ferme
// quand l'objet qui la porte disparaît : il en garde un jeton, une poignée
// de fonction dont le destructeur ferme la liaison.
//
// Rien que le système : les sockets et termios d'un côté, Winsock et l'API
// série de Windows de l'autre.
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <termios.h>
#include <unistd.h>
#endif

namespace matlibre {
namespace {

#ifdef _WIN32
using Prise = SOCKET;
const Prise SANS_PRISE = INVALID_SOCKET;
void fermerPrise(Prise p) { closesocket(p); }
bool portPris() { return WSAGetLastError() == WSAEADDRINUSE; }
bool enAttente() {
    const int e = WSAGetLastError();
    return e == WSAEWOULDBLOCK || e == WSAEINPROGRESS;
}
int sonder(pollfd* d, unsigned long n, int ms) { return WSAPoll(d, n, ms); }
void sansBlocage(Prise p) {
    u_long un = 1;
    ioctlsocket(p, FIONBIO, &un);
}
void demarrerReseau() {
    static const int etat = [] {
        WSADATA d;
        return WSAStartup(MAKEWORD(2, 2), &d);
    }();
    (void)etat;
}
#else
using Prise = int;
const Prise SANS_PRISE = -1;
void fermerPrise(Prise p) { ::close(p); }
bool portPris() { return errno == EADDRINUSE; }
bool enAttente() {
    return errno == EWOULDBLOCK || errno == EAGAIN || errno == EINPROGRESS || errno == EINTR;
}
int sonder(pollfd* d, nfds_t n, int ms) { return ::poll(d, n, ms); }
void sansBlocage(Prise p) {
    fcntl(p, F_SETFL, fcntl(p, F_GETFL, 0) | O_NONBLOCK);
    // Un programme lancé par « system » ne doit pas tenir la liaison ouverte.
    fcntl(p, F_SETFD, FD_CLOEXEC);
#ifdef SO_NOSIGPIPE
    // macOS : écrire à un correspondant parti rend une erreur au lieu
    // d'arrêter le programme.
    const int un = 1;
    setsockopt(p, SOL_SOCKET, SO_NOSIGPIPE, &un, sizeof un);
#endif
}
void demarrerReseau() {}
#endif

#ifdef MSG_NOSIGNAL
const int DRAPEAUX_ENVOI = MSG_NOSIGNAL;
#else
const int DRAPEAUX_ENVOI = 0;
#endif

struct Liaison {
    enum class Genre { Client, Serveur, Serie } genre = Genre::Client;
    Prise prise = SANS_PRISE;    // la liaison elle-même (ou le client d'un serveur)
    Prise ecoute = SANS_PRISE;   // serveur : la prise qui attend un client
#ifdef _WIN32
    HANDLE serie = INVALID_HANDLE_VALUE;
#endif
#ifndef _WIN32
    dev_t appareil = 0;          // port série : l'appareil lui-même
#endif
    std::string recu;            // lu du système, pas encore rendu
    unsigned long long pris = 0; // octets rendus depuis l'ouverture
    std::string adresse;         // serveur : l'adresse du client
    int port = 0;
    std::mutex verrou;
    // Les rappels de l'objet : quand appeler BytesAvailableFcn, et ce qu'on
    // lui a déjà signalé.
    std::weak_ptr<ChampsStructure> objet;
    std::string classeObjet;
    // L'interpréteur qui a posé les rappels : un travailleur de « parfeval »
    // qui attend n'appelle pas ceux du programme.
    const Interpreteur* maitre = nullptr;
    std::map<std::string, Valeur> rappels;   // par propriété, sans l'objet (affaiblir)
    enum class Mode { Aucun, Octets, Ligne } mode = Mode::Aucun;
    unsigned long long pas = 64, signale = 0;
    std::string fin;
    bool suivreConnexion = false, connexionSignalee = false;
    bool enRappel = false;

    ~Liaison() {
        if (prise != SANS_PRISE) fermerPrise(prise);
        if (ecoute != SANS_PRISE) fermerPrise(ecoute);
#ifdef _WIN32
        if (serie != INVALID_HANDLE_VALUE) CloseHandle(serie);
#endif
    }
    bool ouverte() const {
#ifdef _WIN32
        if (genre == Genre::Serie) return serie != INVALID_HANDLE_VALUE;
#endif
        return prise != SANS_PRISE;
    }
    unsigned long long total() const { return pris + recu.size(); }
    std::string prendre(std::size_t n) {
        std::string s = recu.substr(0, n);
        recu.erase(0, n);
        pris += s.size();
        return s;
    }
    void rompre() {
        if (prise != SANS_PRISE) fermerPrise(prise);
        prise = SANS_PRISE;
#ifdef _WIN32
        if (serie != INVALID_HANDLE_VALUE) CloseHandle(serie);
        serie = INVALID_HANDLE_VALUE;
#endif
        adresse.clear();
        port = 0;
    }
    void fermer() {
        rompre();
        if (ecoute != SANS_PRISE) fermerPrise(ecoute);
        ecoute = SANS_PRISE;
        mode = Mode::Aucun;
        suivreConnexion = false;
    }
};

struct Registre {
    std::mutex verrou;
    std::map<int, std::shared_ptr<Liaison>> liaisons;
    int prochain = 1;
};
Registre& registre() {
    // Jamais détruit : un objet qui survit à la fin du programme ferme
    // encore sa liaison.
    static Registre* r = new Registre;
    return *r;
}

std::shared_ptr<Liaison> liaisonDe(const Valeur& v) {
    Registre& r = registre();
    std::lock_guard<std::mutex> garde(r.verrou);
    const auto trouve = r.liaisons.find((int)v.scal());
    if (trouve == r.liaisons.end())
        erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
    return trouve->second;
}

// [numero, jeton] : la liaison dure autant que le jeton.
std::vector<Valeur> inscrire(std::shared_ptr<Liaison> l) {
    Registre& r = registre();
    int numero = 0;
    {
        std::lock_guard<std::mutex> garde(r.verrou);
        numero = r.prochain++;
        r.liaisons[numero] = std::move(l);
    }
    std::shared_ptr<Fonction> jeton(new Fonction, [numero](Fonction* f) {
        std::shared_ptr<Liaison> derniere;
        Registre& registreCourant = registre();
        {
            std::lock_guard<std::mutex> garde(registreCourant.verrou);
            const auto trouve = registreCourant.liaisons.find(numero);
            if (trouve != registreCourant.liaisons.end()) {
                derniere = std::move(trouve->second);
                registreCourant.liaisons.erase(trouve);
            }
        }
        delete f;
    });
    jeton->nom = "liaison";
    return {Valeur::scalaire(numero), Valeur::poignee(jeton)};
}

#ifndef _WIN32
// Le système dit-il qu'il y a quelque chose à lire sur P, sans attendre ?
bool lisible(Prise p) {
    if (p < 0 || p >= FD_SETSIZE) return false;
    fd_set lecture;
    FD_ZERO(&lecture);
    FD_SET(p, &lecture);
    timeval rien{};
    return ::select(p + 1, &lecture, nullptr, nullptr, &rien) > 0;
}
#endif

// Prend au système tout ce qui est arrivé, en attendant au plus MS
// millisecondes que quelque chose arrive. Un serveur sans client regarde
// s'il s'en présente un ; ACCEPTER : il ne fait que cela.
void puiser(Liaison& l, int ms, bool accepter = false) {
    std::lock_guard<std::mutex> garde(l.verrou);
    if (l.genre == Liaison::Genre::Serie) {
        // Pas de « poll » ici : macOS ne le fait pas sur tous ses ports.
        const auto fin = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
        char tampon[4096];
        for (;;) {
            if (!l.ouverte()) return;
#ifdef _WIN32
            DWORD lus = 0;
            const bool perdu = !ReadFile(l.serie, tampon, sizeof tampon, &lus, nullptr);
#else
            // Un port muet et un port débranché rendent tous deux zéro octet.
            // Le second se dit pourtant lisible (macOS), ou ne connaît plus ses
            // réglages (Linux).
            const bool annonce = lisible(l.prise);
            const ssize_t rendu = ::read(l.prise, tampon, sizeof tampon);
            termios reglages{};
            const bool perdu = (rendu < 0 && !enAttente()) ||
                               (rendu == 0 &&
                                (annonce || tcgetattr(l.prise, &reglages) != 0));
            const std::size_t lus = rendu > 0 ? (std::size_t)rendu : 0;
#endif
            if (perdu) {
                l.rompre();
                return;
            }
            l.recu.append(tampon, lus);
            if (lus == sizeof tampon) continue;
            if (lus > 0 || std::chrono::steady_clock::now() >= fin) return;
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    }
    if (l.genre == Liaison::Genre::Serveur && l.prise == SANS_PRISE) {
        pollfd d{};
        d.fd = l.ecoute;
        d.events = POLLIN;
        if (sonder(&d, 1, ms) <= 0) return;
        sockaddr_storage a{};
        socklen_t taille = sizeof a;
        const Prise p = ::accept(l.ecoute, (sockaddr*)&a, &taille);
        if (p == SANS_PRISE) return;
        sansBlocage(p);
        char hote[NI_MAXHOST] = "", service[NI_MAXSERV] = "";
        getnameinfo((sockaddr*)&a, taille, hote, sizeof hote, service, sizeof service,
                    NI_NUMERICHOST | NI_NUMERICSERV);
        l.prise = p;
        l.adresse = hote;
        // Une adresse IPv4 reçue par une prise IPv6.
        if (l.adresse.rfind("::ffff:", 0) == 0) l.adresse.erase(0, 7);
        l.port = std::atoi(service);
        ms = 0;
    }
    if (l.prise == SANS_PRISE || accepter) return;
    pollfd d{};
    d.fd = l.prise;
    d.events = POLLIN;
    if (sonder(&d, 1, ms) <= 0) return;
    char tampon[65536];
    for (;;) {
#ifdef _WIN32
        const int lus = ::recv(l.prise, tampon, (int)sizeof tampon, 0);
#else
        const ssize_t lus = ::recv(l.prise, tampon, sizeof tampon, 0);
#endif
        if (lus > 0) {
            l.recu.append(tampon, (std::size_t)lus);
            continue;
        }
        if (lus < 0 && enAttente()) return;
        // Le correspondant a fermé : ce qui était arrivé se lit encore.
        l.rompre();
        return;
    }
}

void puiserToutes() {
    std::vector<std::shared_ptr<Liaison>> copie;
    {
        Registre& r = registre();
        std::lock_guard<std::mutex> garde(r.verrou);
        for (const auto& kv : r.liaisons) copie.push_back(kv.second);
    }
    for (const auto& l : copie) puiser(*l, 0);
}

// Attend que CONDITION tienne, au plus DELAI secondes, en laissant passer
// une demande d'arrêt.
template <typename C>
bool attendre(Liaison& l, double delai, C condition) {
    const auto debut = std::chrono::steady_clock::now();
    for (;;) {
        puiser(l, 0);
        if (condition()) return true;
        verifierInterruption();
        const double passe =
            std::chrono::duration<double>(std::chrono::steady_clock::now() - debut).count();
        if (passe >= delai || !(l.ouverte() || l.genre == Liaison::Genre::Serveur)) return false;
        puiser(l, (int)std::min(20.0, std::ceil(1000 * (delai - passe))));
    }
}

Valeur octets(const std::string& s) {
    Valeur v = Valeur::ligne(std::vector<double>(s.size()));
    for (std::size_t k = 0; k < s.size(); ++k) v.re[k] = (unsigned char)s[k];
    v.classe = Classe::UInt8;
    if (s.empty()) v.dims = {0, 0};
    return v;
}

std::string enOctets(const Valeur& v) {
    std::string s(v.nelem(), '\0');
    for (std::size_t k = 0; k < s.size(); ++k) s[k] = (char)(unsigned char)v.re[k];
    return s;
}

// --- TCP/IP -----------------------------------------------------------------

struct Adresses {
    addrinfo* liste = nullptr;
    ~Adresses() {
        if (liste) freeaddrinfo(liste);
    }
};

void resoudre(const std::string& hote, int port, bool ecoute, Adresses& a) {
    demarrerReseau();
    addrinfo souhait{};
    souhait.ai_family = AF_UNSPEC;
    souhait.ai_socktype = SOCK_STREAM;
    if (ecoute) souhait.ai_flags = AI_PASSIVE;
    const std::string service = std::to_string(port);
    if (getaddrinfo(hote.c_str(), service.c_str(), &souhait, &a.liste) != 0) a.liste = nullptr;
}

// Ouvre une prise d'écoute à HOTE et PORT ; rend SANS_PRISE si aucune
// adresse ne convient. « :: » reçoit aussi les clients IPv4.
Prise ecouter(const std::string& hote, int port, std::string& adresse) {
    Adresses a;
    resoudre(hote, port, true, a);
    std::vector<addrinfo*> essais;
    for (addrinfo* x = a.liste; x; x = x->ai_next)
        if (x->ai_family == AF_INET) essais.push_back(x);
    for (addrinfo* x = a.liste; x; x = x->ai_next)
        if (x->ai_family != AF_INET) essais.push_back(x);
    for (addrinfo* x : essais) {
        const Prise p = ::socket(x->ai_family, x->ai_socktype, x->ai_protocol);
        if (p == SANS_PRISE) continue;
#ifndef _WIN32
        // Un port libéré à l'instant se reprend tout de suite.
        int un = 1;
        ::setsockopt(p, SOL_SOCKET, SO_REUSEADDR, (const char*)&un, sizeof un);
#endif
        int zero = 0;
        if (x->ai_family == AF_INET6)
            ::setsockopt(p, IPPROTO_IPV6, IPV6_V6ONLY, (const char*)&zero, sizeof zero);
        if (::bind(p, x->ai_addr, (socklen_t)x->ai_addrlen) != 0 || ::listen(p, 1) != 0) {
            // « localhost » vaut souvent 127.0.0.1 et ::1 : un port pris sur
            // la première est pris. Écouter sur la seconde ferait un serveur
            // que personne ne joint.
            const bool pris = portPris();
            fermerPrise(p);
            if (pris) break;
            continue;
        }
        sansBlocage(p);
        char numero[NI_MAXHOST] = "";
        getnameinfo(x->ai_addr, (socklen_t)x->ai_addrlen, numero, sizeof numero, nullptr, 0,
                    NI_NUMERICHOST);
        adresse = numero;
        return p;
    }
    return SANS_PRISE;
}

std::vector<Valeur> fnTcpOuvrir(Interpreteur&, Arguments args, int) {
    exigerArguments(args, 4, 4, "matlibre_tcp_ouvrir");
    const std::string hote = args[0].versTexte();
    const int port = (int)args[1].scal();
    const double delai = args[2].scal();
    Adresses a;
    resoudre(hote, port, false, a);
    const auto debut = std::chrono::steady_clock::now();
    for (addrinfo* x = a.liste; x; x = x->ai_next) {
        const Prise p = ::socket(x->ai_family, x->ai_socktype, x->ai_protocol);
        if (p == SANS_PRISE) continue;
        auto l = std::make_shared<Liaison>();
        l->prise = p;
        sansBlocage(p);
        int un = 1;
        if (!args[3].vrai()) ::setsockopt(p, IPPROTO_TCP, TCP_NODELAY, (const char*)&un, sizeof un);
        bool etabli = ::connect(p, x->ai_addr, (socklen_t)x->ai_addrlen) == 0;
        if (!etabli && !enAttente()) continue;
        while (!etabli) {
            pollfd d{};
            d.fd = p;
            d.events = POLLOUT;
            const int pret = sonder(&d, 1, 20);
            if (pret > 0) {
                int faute = 0;
                socklen_t taille = sizeof faute;
                ::getsockopt(p, SOL_SOCKET, SO_ERROR, (char*)&faute, &taille);
                etabli = faute == 0;
                break;
            }
            verifierInterruption();
            if (std::chrono::duration<double>(std::chrono::steady_clock::now() - debut).count() >=
                delai)
                break;
        }
        if (etabli) return inscrire(l);
    }
    erreur("MATLAB:networklib:tcpclient:cannotCreateObject",
           "Cannot create a communication link with the remote server. Please check the input "
           "arguments (ADDRESS and PORT) and make sure the server is running.");
}

std::vector<Valeur> fnTcpEcouter(Interpreteur&, Arguments args, int) {
    exigerArguments(args, 2, 2, "matlibre_tcp_ecouter");
    const std::string hote = args[0].versTexte();
    const int port = (int)args[1].scal();
    std::string adresse;
    Prise p = ecouter(hote, port, adresse);
    // Une machine sans IPv6 : « toute adresse » s'écrit alors 0.0.0.0.
    if (p == SANS_PRISE && hote == "::") {
        p = ecouter("0.0.0.0", port, adresse);
        adresse = hote;
    }
    if (p == SANS_PRISE)
        erreur("MATLAB:networklib:tcpserver:cannotCreateObject",
               "Cannot create a TCP/IP server at address '" + hote + "' and port " +
                   std::to_string(port) + ". Check that the address belongs to this computer and "
                   "that the port is not in use.");
    auto l = std::make_shared<Liaison>();
    l->genre = Liaison::Genre::Serveur;
    l->ecoute = p;
    auto r = inscrire(l);
    r.push_back(Valeur::texte(adresse));
    return r;
}

// --- serveur d'écho : echotcpip ---------------------------------------------

// Un fil à part, comme un autre programme de la machine : il ne touche ni à
// l'interpréteur ni aux liaisons.
struct Echo {
    Prise ecoute = SANS_PRISE;
    std::atomic<bool> fin{false};
    std::thread fil;

    ~Echo() {
        fin = true;
        if (fil.joinable()) fil.join();
        if (ecoute != SANS_PRISE) fermerPrise(ecoute);
    }
    void servir() {
        std::vector<Prise> clients;
        std::vector<std::string> attente;
        char tampon[4096];
        while (!fin) {
            std::vector<pollfd> d(1 + clients.size());
            d[0].fd = ecoute;
            d[0].events = POLLIN;
            for (std::size_t k = 0; k < clients.size(); ++k) {
                d[k + 1].fd = clients[k];
                // Un client qui ne lit pas son écho ne fait pas grossir le tampon.
                d[k + 1].events = (short)((attente[k].size() < 65536 ? POLLIN : 0) |
                                          (attente[k].empty() ? 0 : POLLOUT));
            }
            if (sonder(d.data(), (unsigned)d.size(), 50) <= 0) continue;
            for (std::size_t k = clients.size(); k-- > 0;) {
                bool ferme = false;
                if (d[k + 1].revents & (POLLIN | POLLHUP | POLLERR)) {
                    const auto lus = ::recv(clients[k], tampon, sizeof tampon, 0);
                    if (lus > 0) attente[k].append(tampon, (std::size_t)lus);
                    else if (lus == 0 || !enAttente()) ferme = true;
                }
                if (!ferme && !attente[k].empty()) {
                    const auto mis = ::send(clients[k], attente[k].data(),
                                            (int)attente[k].size(), DRAPEAUX_ENVOI);
                    if (mis > 0) attente[k].erase(0, (std::size_t)mis);
                    else if (mis < 0 && !enAttente()) ferme = true;
                }
                if (ferme) {
                    fermerPrise(clients[k]);
                    clients.erase(clients.begin() + (long)k);
                    attente.erase(attente.begin() + (long)k);
                }
            }
            if (d[0].revents & POLLIN) {
                const Prise p = ::accept(ecoute, nullptr, nullptr);
                if (p != SANS_PRISE) {
                    sansBlocage(p);
                    clients.push_back(p);
                    attente.emplace_back();
                }
            }
        }
        for (Prise p : clients) fermerPrise(p);
    }
};

std::unique_ptr<Echo>& echoCourant() {
    static std::unique_ptr<Echo> e;
    return e;
}

std::vector<Valeur> fnEcho(Interpreteur&, Arguments args, int) {
    exigerArguments(args, 1, 2, "echotcpip");
    std::string etat = args[0].versTexte();
    for (char& c : etat) c = (char)std::tolower((unsigned char)c);
    if (etat == "off") {
        echoCourant().reset();
        return {};
    }
    if (etat != "on")
        erreur("MATLAB:echotcpip:invalidState", "STATE must be \"on\" or \"off\".");
    const double port = args.size() < 2 ? 0 : args[1].scal();
    if (!(port >= 1 && port <= 65535) || port != std::floor(port))
        erreur("MATLAB:echotcpip:invalidPort",
               "PORT must be an integer between 1 and 65535, inclusive.");
    if (echoCourant())
        erreur("MATLAB:echotcpip:running",
               "The echo server is already running. Stop it first with echotcpip(\"off\").");
    std::string adresse;
    Prise p = ecouter("::", (int)port, adresse);
    if (p == SANS_PRISE) p = ecouter("0.0.0.0", (int)port, adresse);
    if (p == SANS_PRISE)
        erreur("MATLAB:echotcpip:portInUse",
               "Cannot start the echo server on port " + std::to_string((int)port) +
                   ": the port is in use.");
    auto e = std::make_unique<Echo>();
    e->ecoute = p;
    Echo* serveur = e.get();
    e->fil = std::thread([serveur] { serveur->servir(); });
    echoCourant() = std::move(e);
    return {};
}

// --- port série ---------------------------------------------------------------

[[noreturn]] void serieImpossible(const std::string& port) {
    erreur("MATLAB:serialport:serialport:ConnectionFailed",
           "Unable to connect to the serialport device at port '" + port +
               "'. Verify that a device is connected to the port, the port is not in use, and "
               "all serialport input arguments and parameter values are supported by the "
               "device.");
}

#ifndef _WIN32
speed_t vitesseDe(double bauds, bool& connue) {
    connue = true;
    switch ((long)bauds) {
        case 50: return B50;
        case 75: return B75;
        case 110: return B110;
        case 134: return B134;
        case 150: return B150;
        case 200: return B200;
        case 300: return B300;
        case 600: return B600;
        case 1200: return B1200;
        case 1800: return B1800;
        case 2400: return B2400;
        case 4800: return B4800;
        case 9600: return B9600;
        case 19200: return B19200;
        case 38400: return B38400;
        case 57600: return B57600;
        case 115200: return B115200;
        case 230400: return B230400;
#ifdef B460800
        case 460800: return B460800;
#endif
#ifdef B500000
        case 500000: return B500000;
#endif
#ifdef B576000
        case 576000: return B576000;
#endif
#ifdef B921600
        case 921600: return B921600;
#endif
#ifdef B1000000
        case 1000000: return B1000000;
#endif
#ifdef B1500000
        case 1500000: return B1500000;
#endif
#ifdef B2000000
        case 2000000: return B2000000;
#endif
#ifdef B3000000
        case 3000000: return B3000000;
#endif
        default: break;
    }
    connue = false;
#ifdef __APPLE__
    // termios de macOS prend la vitesse elle-même.
    connue = true;
    return (speed_t)bauds;
#else
    return B9600;
#endif
}
#endif

// matlibre_serie_regler(l, bauds, parite, bits, arrets, flux)
bool reglerSerie(Liaison& l, double bauds, const std::string& parite, int bits, double arrets,
                 const std::string& flux) {
#ifdef _WIN32
    DCB d{};
    d.DCBlength = sizeof d;
    if (!GetCommState(l.serie, &d)) return false;
    d.BaudRate = (DWORD)bauds;
    d.ByteSize = (BYTE)bits;
    d.Parity = parite == "even" ? EVENPARITY : parite == "odd" ? ODDPARITY : NOPARITY;
    d.fParity = d.Parity != NOPARITY;
    d.StopBits = arrets == 2 ? TWOSTOPBITS : arrets == 1.5 ? ONE5STOPBITS : ONESTOPBIT;
    d.fBinary = TRUE;
    d.fOutxCtsFlow = flux == "hardware";
    d.fRtsControl = flux == "hardware" ? RTS_CONTROL_HANDSHAKE : RTS_CONTROL_ENABLE;
    d.fDtrControl = DTR_CONTROL_ENABLE;
    d.fOutX = d.fInX = flux == "software";
    if (!SetCommState(l.serie, &d)) return false;
    // ReadFile rend tout de suite ce qui est arrivé, même rien.
    COMMTIMEOUTS t{};
    t.ReadIntervalTimeout = MAXDWORD;
    t.WriteTotalTimeoutConstant = 10000;
    return SetCommTimeouts(l.serie, &t) != 0;
#else
    termios t{};
    if (tcgetattr(l.prise, &t) != 0) return false;
    cfmakeraw(&t);
    bool connue = false;
    const speed_t v = vitesseDe(bauds, connue);
    if (!connue || cfsetispeed(&t, v) != 0 || cfsetospeed(&t, v) != 0) return false;
    t.c_cflag &= ~(tcflag_t)(CSIZE | PARENB | PARODD | CSTOPB);
    t.c_cflag |= CLOCAL | CREAD;
    t.c_cflag |= bits == 5 ? CS5 : bits == 6 ? CS6 : bits == 7 ? CS7 : CS8;
    if (parite == "even" || parite == "odd") t.c_cflag |= PARENB;
    if (parite == "odd") t.c_cflag |= PARODD;
    if (arrets > 1) t.c_cflag |= CSTOPB;
#ifdef CRTSCTS
    if (flux == "hardware") t.c_cflag |= CRTSCTS;
    else t.c_cflag &= ~(tcflag_t)CRTSCTS;
#endif
    if (flux == "software") t.c_iflag |= IXON | IXOFF;
    t.c_cc[VMIN] = 0;
    t.c_cc[VTIME] = 0;
    return tcsetattr(l.prise, TCSANOW, &t) == 0;
#endif
}

bool ouvrirPort(Liaison& l, const std::string& nom) {
    l.genre = Liaison::Genre::Serie;
#ifdef _WIN32
    l.serie = CreateFileA(("\\\\.\\" + nom).c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr,
                          OPEN_EXISTING, 0, nullptr);
    return l.serie != INVALID_HANDLE_VALUE;
#else
    // Le port n'est qu'à nous : un second serialport échoue. TIOCEXCL le dit
    // aux autres programmes, mais laisse passer l'administrateur, et macOS
    // ne l'applique pas à tous ses ports : ici, c'est le registre qui le sait.
    struct stat etat{};
    if (::stat(nom.c_str(), &etat) != 0) return false;
    {
        Registre& r = registre();
        std::lock_guard<std::mutex> garde(r.verrou);
        for (const auto& kv : r.liaisons)
            if (kv.second->genre == Liaison::Genre::Serie && kv.second->ouverte() &&
                kv.second->appareil == etat.st_rdev)
                return false;
    }
    l.appareil = etat.st_rdev;
    l.prise = ::open(nom.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
    if (l.prise == SANS_PRISE) return false;
    if (!isatty(l.prise)) return false;
    return ioctl(l.prise, TIOCEXCL) == 0;
#endif
}

std::vector<Valeur> fnSerieOuvrir(Interpreteur&, Arguments args, int) {
    exigerArguments(args, 6, 6, "matlibre_serie_ouvrir");
    const std::string port = args[0].versTexte();
    auto l = std::make_shared<Liaison>();
    if (!ouvrirPort(*l, port) ||
        !reglerSerie(*l, args[1].scal(), args[2].versTexte(), (int)args[3].scal(),
                     args[4].scal(), args[5].versTexte()))
        serieImpossible(port);
    return inscrire(l);
}

std::vector<Valeur> fnSerieRegler(Interpreteur&, Arguments args, int) {
    exigerArguments(args, 6, 6, "matlibre_serie_regler");
    auto l = liaisonDe(args[0]);
    if (!reglerSerie(*l, args[1].scal(), args[2].versTexte(), (int)args[3].scal(),
                     args[4].scal(), args[5].versTexte()))
        erreur("MATLAB:serialport:serialport:SetFailed",
               "The device does not support this communication setting.");
    return {};
}

// matlibre_serie_broches(l) : [CTS DSR CD RI] ; matlibre_serie_broches(l,
// 'rts'|'dtr'|'break', etat) commande une broche.
std::vector<Valeur> fnSerieBroches(Interpreteur&, Arguments args, int) {
    exigerArguments(args, 1, 3, "matlibre_serie_broches");
    auto l = liaisonDe(args[0]);
    if (args.size() == 1) {
        double r[4] = {0, 0, 0, 0};
#ifdef _WIN32
        DWORD m = 0;
        if (GetCommModemStatus(l->serie, &m)) {
            r[0] = (m & MS_CTS_ON) != 0;
            r[1] = (m & MS_DSR_ON) != 0;
            r[2] = (m & MS_RLSD_ON) != 0;
            r[3] = (m & MS_RING_ON) != 0;
        }
#else
        int m = 0;
        if (ioctl(l->prise, TIOCMGET, &m) == 0) {
            r[0] = (m & TIOCM_CTS) != 0;
            r[1] = (m & TIOCM_DSR) != 0;
            r[2] = (m & TIOCM_CAR) != 0;
            r[3] = (m & TIOCM_RNG) != 0;
        }
#endif
        return {Valeur::ligne({r[0], r[1], r[2], r[3]})};
    }
    const std::string broche = args[1].versTexte();
    const double etat = args.size() > 2 ? args[2].scal() : 0;
    bool fait = false;
#ifdef _WIN32
    if (broche == "break") {
        fait = SetCommBreak(l->serie) != 0;
        Sleep((DWORD)etat);
        fait = ClearCommBreak(l->serie) != 0 && fait;
    } else {
        const DWORD f = broche == "rts" ? (etat != 0 ? SETRTS : CLRRTS)
                                        : (etat != 0 ? SETDTR : CLRDTR);
        fait = EscapeCommFunction(l->serie, f) != 0;
    }
#else
    if (broche == "break") {
        fait = ioctl(l->prise, TIOCSBRK) == 0;
        std::this_thread::sleep_for(std::chrono::duration<double, std::milli>(etat));
        fait = ioctl(l->prise, TIOCCBRK) == 0 && fait;
    } else {
        int bit = broche == "rts" ? TIOCM_RTS : TIOCM_DTR;
        fait = ioctl(l->prise, etat != 0 ? TIOCMBIS : TIOCMBIC, &bit) == 0;
    }
#endif
    if (!fait)
        erreur("MATLAB:serialport:serialport:SetFailed",
               "The device does not support this operation.");
    return {};
}

// matlibre_ports_serie() : les noms des ports ; matlibre_ports_serie(true),
// ceux qu'on peut ouvrir maintenant.
std::vector<Valeur> fnPortsSerie(Interpreteur&, Arguments args, int) {
    std::vector<std::string> ports;
#ifdef _WIN32
    for (int k = 1; k <= 256; ++k) {
        const std::string nom = "COM" + std::to_string(k);
        char cible[1024];
        if (QueryDosDeviceA(nom.c_str(), cible, sizeof cible) != 0) ports.push_back(nom);
    }
#else
    namespace fs = std::filesystem;
    std::error_code ec;
#ifdef __APPLE__
    for (const auto& e : fs::directory_iterator("/dev", ec)) {
        const std::string nom = e.path().filename().string();
        if (nom.rfind("cu.", 0) == 0 || nom.rfind("tty.", 0) == 0)
            ports.push_back(e.path().string());
    }
#else
    // Un port existe s'il a un appareil derrière lui ; les ttyS que le
    // noyau crée d'avance, sans circuit, portent le type 0.
    for (const auto& e : fs::directory_iterator("/sys/class/tty", ec)) {
        if (!fs::exists(e.path() / "device", ec)) continue;
        std::ifstream type(e.path() / "type");
        int t = 1;
        if (type && (type >> t) && t == 0) continue;
        const std::string chemin = "/dev/" + e.path().filename().string();
        if (fs::exists(chemin, ec)) ports.push_back(chemin);
    }
#endif
#endif
    std::sort(ports.begin(), ports.end());
    Valeur v;
    v.classe = Classe::Chaine;
    for (const auto& p : ports) {
        if (!args.empty() && args[0].vrai()) {
            Liaison essai;
            if (!ouvrirPort(essai, p)) continue;
        }
        v.chaines.push_back(p);
    }
    v.dims = {v.chaines.empty() ? 0 : 1, (int)v.chaines.size()};
    return {v};
}

// --- octets -------------------------------------------------------------------

// matlibre_liaison_lire(l, n, delai, taille) : N octets, ou ce qui est
// arrivé au bout du délai, par valeurs entières de TAILLE octets — le
// début d'une valeur incomplète reste pour la lecture suivante ; N infini :
// tout ce qui est là, sans attendre.
std::vector<Valeur> fnLire(Interpreteur&, Arguments args, int) {
    exigerArguments(args, 4, 4, "matlibre_liaison_lire");
    auto l = liaisonDe(args[0]);
    const double n = args[1].scal();
    if (std::isfinite(n)) attendre(*l, args[2].scal(), [&] { return (double)l->recu.size() >= n; });
    else puiser(*l, 0);
    std::lock_guard<std::mutex> garde(l->verrou);
    const std::size_t taille = (std::size_t)std::max(1.0, args[3].scal());
    const std::size_t pris = (std::size_t)std::min(n, (double)l->recu.size());
    return {octets(l->prendre(pris - pris % taille))};
}

// matlibre_liaison_ligne(l, fin, delai) : [octets, trouve], jusqu'à la fin
// de ligne, qui est retirée ; rien n'est pris si elle n'arrive pas.
std::vector<Valeur> fnLigne(Interpreteur&, Arguments args, int) {
    exigerArguments(args, 3, 3, "matlibre_liaison_ligne");
    auto l = liaisonDe(args[0]);
    const std::string fin = enOctets(args[1]);
    std::size_t place = std::string::npos, vu = 0;
    const bool trouve = attendre(*l, args[2].scal(), [&] {
        std::lock_guard<std::mutex> garde(l->verrou);
        place = l->recu.find(fin, vu);
        vu = l->recu.size() >= fin.size() ? l->recu.size() - fin.size() + 1 : 0;
        return place != std::string::npos;
    });
    if (!trouve) return {octets(""), Valeur::booleen(false)};
    std::lock_guard<std::mutex> garde(l->verrou);
    const std::string s = l->prendre(place);
    l->prendre(fin.size());
    return {octets(s), Valeur::booleen(true)};
}

std::vector<Valeur> fnEcrire(Interpreteur&, Arguments args, int) {
    exigerArguments(args, 3, 3, "matlibre_liaison_ecrire");
    auto l = liaisonDe(args[0]);
    const std::string s = enOctets(args[1]);
    const double delai = args[2].scal();
    const auto debut = std::chrono::steady_clock::now();
    std::size_t fait = 0;
    puiser(*l, 0);
    while (fait < s.size()) {
        if (!l->ouverte()) return {Valeur::scalaire((double)fait)};
#ifdef _WIN32
        if (l->genre == Liaison::Genre::Serie) {
            DWORD ecrits = 0;
            const DWORD demande = (DWORD)std::min<std::size_t>(s.size() - fait, 65536);
            if (!WriteFile(l->serie, s.data() + fait, demande, &ecrits, nullptr)) break;
            fait += ecrits;
            if (ecrits == 0) break;
            continue;
        }
        const int ecrits = ::send(l->prise, s.data() + fait,
                                  (int)std::min<std::size_t>(s.size() - fait, 1 << 20), 0);
#else
        const ssize_t ecrits = l->genre == Liaison::Genre::Serie
                                   ? ::write(l->prise, s.data() + fait, s.size() - fait)
                                   : ::send(l->prise, s.data() + fait, s.size() - fait,
                                            DRAPEAUX_ENVOI);
#endif
        if (ecrits > 0) {
            fait += (std::size_t)ecrits;
            continue;
        }
        if (ecrits < 0 && !enAttente()) {
            std::lock_guard<std::mutex> garde(l->verrou);
            l->rompre();
            break;
        }
        verifierInterruption();
        if (std::chrono::duration<double>(std::chrono::steady_clock::now() - debut).count() >=
            delai)
            break;
        // Le tampon du système est plein : on vide les autres liaisons du
        // programme, dont l'une est peut-être à l'autre bout de celle-ci.
        puiserToutes();
        if (!l->ouverte()) break;
        pollfd d{};
        d.fd = l->prise;
        d.events = POLLOUT;
        sonder(&d, 1, 10);
    }
    return {Valeur::scalaire((double)fait)};
}

// [disponibles, ouverte, adresse, port] = matlibre_liaison_etat(l)
std::vector<Valeur> fnEtat(Interpreteur&, Arguments args, int) {
    exigerArguments(args, 1, 1, "matlibre_liaison_etat");
    auto l = liaisonDe(args[0]);
    puiser(*l, 0);
    std::lock_guard<std::mutex> garde(l->verrou);
    return {Valeur::scalaire((double)l->recu.size()), Valeur::booleen(l->ouverte()),
            Valeur::texte(l->adresse), Valeur::scalaire(l->port)};
}

std::vector<Valeur> fnVider(Interpreteur&, Arguments args, int) {
    exigerArguments(args, 2, 2, "matlibre_liaison_vider");
    auto l = liaisonDe(args[0]);
    const std::string quoi = args[1].versTexte();
    puiser(*l, 0);
    std::lock_guard<std::mutex> garde(l->verrou);
    if (quoi != "output") l->prendre(l->recu.size());
#ifndef _WIN32
    if (l->genre == Liaison::Genre::Serie && l->ouverte())
        tcflush(l->prise, quoi == "input" ? TCIFLUSH : quoi == "output" ? TCOFLUSH : TCIOFLUSH);
#else
    if (l->genre == Liaison::Genre::Serie && l->ouverte())
        PurgeComm(l->serie, (quoi != "output" ? PURGE_RXCLEAR : 0) |
                                (quoi != "input" ? PURGE_TXCLEAR : 0));
#endif
    return {};
}

std::vector<Valeur> fnFermer(Interpreteur&, Arguments args, int) {
    exigerArguments(args, 1, 1, "matlibre_liaison_fermer");
    std::shared_ptr<Liaison> derniere;
    {
        Registre& r = registre();
        std::lock_guard<std::mutex> garde(r.verrou);
        const auto trouve = r.liaisons.find((int)args[0].scal());
        if (trouve == r.liaisons.end()) return {};
        derniere = std::move(trouve->second);
        r.liaisons.erase(trouve);
    }
    // Un de ses rappels est peut-être en cours, qui la tient encore : elle
    // se ferme maintenant, et n'en appelle plus.
    std::lock_guard<std::mutex> garde(derniere->verrou);
    derniere->fermer();
    return {};
}

// Un rappel qui nomme l'objet, « @(~,~) readline(t) », le capture : rangé
// tel quel dans l'objet, il le tiendrait en vie, et « clear t » ne
// fermerait rien. AFFAIBLIR y remplace l'objet par une coquille sans
// champs, que RETABLIR remplit de nouveau au moment de l'appel. Les
// cellules et les fonctions capturées à leur tour sont suivies.
Valeur remplacerObjet(const Valeur& v, const std::shared_ptr<ChampsStructure>& ancien,
                      const std::shared_ptr<ChampsStructure>& nouveau, const std::string& classe) {
    Valeur r = v;
    if (v.classe == Classe::Objet && v.poigneeObjet && v.nomObjet == classe && v.st == ancien) {
        r.st = nouveau;
    } else if (v.classe == Classe::Cellule) {
        for (auto& c : r.cellules) c = remplacerObjet(c, ancien, nouveau, classe);
    } else if (v.estFonction() && v.fn && v.fn->capture) {
        auto f = std::make_shared<Fonction>(*v.fn);
        f->capture = std::make_shared<std::unordered_map<std::string, Valeur>>();
        for (const auto& kv : *v.fn->capture)
            (*f->capture)[kv.first] = remplacerObjet(kv.second, ancien, nouveau, classe);
        r.fn = f;
    }
    return r;
}

// matlibre_liaison_rappel(objet, l, propriete, f) range un rappel ;
// matlibre_liaison_rappel(objet, l, propriete) le rend.
std::vector<Valeur> fnRappel(Interpreteur&, Arguments args, int) {
    exigerArguments(args, 3, 4, "matlibre_liaison_rappel");
    auto l = liaisonDe(args[1]);
    const std::string propriete = args[2].versTexte();
    const Valeur& objet = args[0];
    if (args.size() == 4) {
        // L'ancien se libère hors du verrou : il tient peut-être une autre
        // liaison.
        Valeur rappel = remplacerObjet(args[3], objet.st, nullptr, objet.nomObjet);
        std::lock_guard<std::mutex> garde(l->verrou);
        std::swap(l->rappels[propriete], rappel);
        return {};
    }
    const auto trouve = l->rappels.find(propriete);
    if (trouve == l->rappels.end()) return {Valeur::vide()};
    return {remplacerObjet(trouve->second, nullptr, objet.st, objet.nomObjet)};
}

// matlibre_liaison_suivre(objet, l, mode, pas, fin, connexion) : quand
// appeler BytesAvailableFcn ('off', 'byte' ou 'terminator'), et s'il faut
// appeler ConnectionChangedFcn. Ce qui est déjà arrivé ne compte pas.
std::vector<Valeur> fnSuivre(Interpreteur& it, Arguments args, int) {
    exigerArguments(args, 6, 6, "matlibre_liaison_suivre");
    auto l = liaisonDe(args[1]);
    const std::string mode = args[2].versTexte();
    puiser(*l, 0, true);
    const bool change = mode != "off" && l->mode == Liaison::Mode::Aucun;
    if (change) puiser(*l, 0);
    std::lock_guard<std::mutex> garde(l->verrou);
    l->objet = args[0].st;
    l->maitre = &it;
    l->classeObjet = args[0].nomObjet;
    l->mode = mode == "byte" ? Liaison::Mode::Octets
              : mode == "terminator" ? Liaison::Mode::Ligne : Liaison::Mode::Aucun;
    l->pas = (unsigned long long)std::max(1.0, args[3].scal());
    l->fin = enOctets(args[4]);
    l->signale = l->total();
    const bool suivre = args[5].vrai();
    if (suivre && !l->suivreConnexion) l->connexionSignalee = l->ouverte();
    l->suivreConnexion = suivre;
    return {};
}

// Appelle une propriété de rappel de l'objet, avec l'objet et l'événement.
// Une erreur s'affiche et le programme continue, comme pour un bouton.
void appelerRappel(Interpreteur& it, Liaison& l, const char* propriete, const char* nom) {
    Valeur objet = Valeur::structureVide();
    objet.st = l.objet.lock();
    if (!objet.st) return;
    objet.classe = Classe::Objet;
    objet.nomObjet = l.classeObjet;
    objet.poigneeObjet = true;
    objet.dims = {1, 1};
    const auto trouve = l.rappels.find(propriete);
    if (trouve == l.rappels.end()) return;
    const Valeur rappel = remplacerObjet(trouve->second, nullptr, objet.st, l.classeObjet);
    if (!rappel.estFonction()) return;
    Valeur evenement = Valeur::structureVide();
    evenement.poserChamp("Source", objet);
    evenement.poserChamp("EventName", Valeur::texte(nom));
    evenement.poserChamp("AbsTime", it.appeler("datetime", {Valeur::texte("now")}, 1)[0]);
    evenement.classe = Classe::Objet;
    evenement.nomObjet = "event.EventData";
    l.enRappel = true;
    try {
        it.annoncerRappel();
        it.appelerValeur(rappel, {objet, evenement}, 0);
    } catch (const ErreurMatlab& e) {
        it.sortie() << rapportErreur(e) << "Error while evaluating " << l.classeObjet << " "
                    << propriete << ".\n";
        it.sortie().flush();
    } catch (...) {
        l.enRappel = false;
        throw;
    }
    l.enRappel = false;
}

std::vector<std::shared_ptr<Liaison>> liaisonsSuivies(const Interpreteur& it) {
    std::vector<std::shared_ptr<Liaison>> r;
    Registre& reg = registre();
    std::lock_guard<std::mutex> garde(reg.verrou);
    for (const auto& kv : reg.liaisons)
        if (kv.second->maitre == &it &&
            (kv.second->mode != Liaison::Mode::Aucun || kv.second->suivreConnexion))
            r.push_back(kv.second);
    return r;
}

}  // namespace

bool liaisonsASuivre(const Interpreteur& it) { return !liaisonsSuivies(it).empty(); }

bool traiterLiaisons(Interpreteur& it, std::chrono::steady_clock::time_point echeance) {
    bool appele = false;
    auto tard = [&] { return appele && std::chrono::steady_clock::now() >= echeance; };
    auto connexion = [&](Liaison& l) {
        if (!l.suivreConnexion || l.ouverte() == l.connexionSignalee) return;
        l.connexionSignalee = l.ouverte();
        appelerRappel(it, l, "ConnectionChangedFcn", "ConnectionChanged");
        appele = true;
    };
    for (const auto& l : liaisonsSuivies(it)) {
        if (tard()) break;
        // Un rappel qui attend (« pause ») ne s'interrompt pas lui-même.
        if (l->enRappel) continue;
        puiser(*l, 0, true);
        connexion(*l);
        puiser(*l, 0);
        // Ce qui était là en arrivant, pas plus : un appareil qui parle plus
        // vite que son rappel ne travaille ne doit pas retenir le programme.
        const unsigned long long borne = l->total();
        while (l->mode != Liaison::Mode::Aucun && !tard()) {
            verifierInterruption();
            {
                std::lock_guard<std::mutex> garde(l->verrou);
                l->signale = std::max(l->signale, l->pris);
                if (l->mode == Liaison::Mode::Octets) {
                    if (borne < l->signale + l->pas) break;
                    l->signale += l->pas;
                } else {
                    const std::size_t p = l->recu.find(l->fin, (std::size_t)(l->signale - l->pris));
                    if (p == std::string::npos || l->pris + p + l->fin.size() > borne) break;
                    l->signale = l->pris + p + l->fin.size();
                }
            }
            appelerRappel(it, *l, "BytesAvailableFcn", "BytesAvailable");
            appele = true;
        }
        connexion(*l);
    }
    return appele;
}

void enregistrerLiaisons(Interpreteur& it) {
    it.enregistrer("matlibre_tcp_ouvrir", fnTcpOuvrir, "es",
                   "matlibre_tcp_ouvrir  Etablit une liaison TCP/IP.");
    it.enregistrer("matlibre_tcp_ecouter", fnTcpEcouter, "es",
                   "matlibre_tcp_ecouter  Attend un client TCP/IP.");
    it.enregistrer("matlibre_serie_ouvrir", fnSerieOuvrir, "es",
                   "matlibre_serie_ouvrir  Ouvre un port serie.");
    it.enregistrer("matlibre_serie_regler", fnSerieRegler, "es",
                   "matlibre_serie_regler  Regle un port serie.");
    it.enregistrer("matlibre_serie_broches", fnSerieBroches, "es",
                   "matlibre_serie_broches  Lit ou commande les broches d'un port serie.");
    it.enregistrer("matlibre_ports_serie", fnPortsSerie, "es",
                   "matlibre_ports_serie  Noms des ports serie.");
    it.enregistrer("matlibre_liaison_lire", fnLire, "es",
                   "matlibre_liaison_lire  Lit des octets d'une liaison.");
    it.enregistrer("matlibre_liaison_ligne", fnLigne, "es",
                   "matlibre_liaison_ligne  Lit une ligne d'une liaison.");
    it.enregistrer("matlibre_liaison_ecrire", fnEcrire, "es",
                   "matlibre_liaison_ecrire  Ecrit des octets sur une liaison.");
    it.enregistrer("matlibre_liaison_etat", fnEtat, "es",
                   "matlibre_liaison_etat  Octets en attente et etat d'une liaison.");
    it.enregistrer("matlibre_liaison_vider", fnVider, "es",
                   "matlibre_liaison_vider  Oublie les octets en attente.");
    it.enregistrer("matlibre_liaison_suivre", fnSuivre, "es",
                   "matlibre_liaison_suivre  Regle les rappels d'une liaison.");
    it.enregistrer("matlibre_liaison_rappel", fnRappel, "es",
                   "matlibre_liaison_rappel  Range ou rend un rappel d'une liaison.");
    it.enregistrer("echotcpip", fnEcho, "es", "echotcpip  Serveur d'echo TCP/IP.");
    it.enregistrer("matlibre_liaison_fermer", fnFermer, "es",
                   "matlibre_liaison_fermer  Ferme une liaison.");
}

}  // namespace matlibre
