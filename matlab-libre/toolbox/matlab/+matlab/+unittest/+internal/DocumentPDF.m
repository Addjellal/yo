classdef DocumentPDF < handle
%DOCUMENTPDF Un document PDF qui s'écrit page par page (interne).
%   D = matlab.unittest.internal.DocumentPDF(LARGEUR, HAUTEUR) ouvre un
%   document aux pages de cette taille, en points. Les ordonnées partent du
%   haut de la page. ajouterPage, ecrire, rectangle, trait, lier, ancrer et
%   signaler le remplissent ; enregistrer(D, FICHIER, TITRE) l'écrit.
%
%   Le texte emploie les polices que tout lecteur connaît : 1 Helvetica,
%   2 Helvetica-Bold, 3 Courier, et Symbol pour le grec et les signes de
%   mathématiques. Aucune police ne s'embarque dans le fichier ; un
%   caractère qu'elles n'ont pas s'écrit par son code, « U+65E5 ».
%
%   Exemple :
%      d = matlab.unittest.internal.DocumentPDF(595, 842);
%      ajouterPage(d)
%      ecrire(d, 50, 60, 'Bonjour', 1, 12, [0 0 0])
%      nom = [tempname '.pdf'];
%      enregistrer(d, nom, 'Essai')
%      startsWith(fileread(nom), '%PDF-1.4')    % 1
%      delete(nom)
%
%   Voir aussi MATLAB.UNITTEST.INTERNAL.RAPPORTPDF, MATLAB.UNITTEST.INTERNAL.METRIQUESPDF.
    properties (SetAccess = private)
        Largeur
        Hauteur
        Pages = {}
    end
    properties (Access = private)
        Page = {}       % les morceaux de la page courante
        Courante = 0
        Liens = struct('Page', {}, 'Cadre', {}, 'But', {})
        Ancres = struct('Nom', {}, 'Page', {}, 'Y', {})
        Signets = struct('Texte', {}, 'Page', {}, 'Y', {})
        Metriques
    end
    methods
        function d = DocumentPDF(largeur, hauteur)
            d.Largeur = largeur;
            d.Hauteur = hauteur;
            d.Metriques = matlab.unittest.internal.metriquesPDF();
        end
        function ajouterPage(d)
            d.ranger();
            d.Courante = numel(d.Pages) + 1;
            d.Pages{d.Courante} = '';
            d.Page = {};
        end
        function n = nombre(d)
            n = numel(d.Pages);
        end
        function reprendrePage(d, k)
            % Ce qui suit s'ajoute à la page K, déjà passée.
            d.ranger();
            d.Courante = k;
            d.Page = d.Pages(k);
        end
        function ecrire(d, x, y, texte, police, taille, couleur)
            % Le texte commence en X, sa ligne de base est en Y.
            [octets, symbole] = d.coder(texte);
            if isempty(octets)
                return;
            end
            avances = d.avances(octets, symbole, police);
            bords = [1, find(diff(symbole) ~= 0) + 1, numel(octets) + 1];
            depuis = [0, cumsum(avances)] * taille / 1000;
            morceaux = cell(1, numel(bords) - 1);
            for k = 1:numel(morceaux)
                rangs = bords(k):bords(k + 1) - 1;
                if symbole(rangs(1))
                    choisie = 4;
                    % Un signe seul par chasse : Symbol n'en a pas de fixe.
                    lot = '';
                    for r = rangs
                        lot = [lot, sprintf('1 0 0 1 %.2f %.2f Tm (%s) Tj ', ...
                                            x + depuis(r), d.Hauteur - y, ...
                                            proteger(octets(r)))]; %#ok<AGROW>
                    end
                else
                    choisie = police;
                    lot = sprintf('1 0 0 1 %.2f %.2f Tm (%s) Tj ', x + depuis(rangs(1)), ...
                                  d.Hauteur - y, proteger(octets(rangs)));
                end
                morceaux{k} = sprintf('/F%d %g Tf %s', choisie, taille, lot);
            end
            d.Page{end + 1} = sprintf('BT %s rg %sET\n', teinte(couleur), [morceaux{:}]);
        end
        function rectangle(d, x, y, largeur, hauteur, couleur)
            % Plein ; Y est son bord du haut.
            d.Page{end + 1} = sprintf('%s rg %.2f %.2f %.2f %.2f re f\n', teinte(couleur), ...
                                      x, d.Hauteur - y - hauteur, largeur, hauteur);
        end
        function trait(d, x1, x2, y, couleur)
            d.rectangle(x1, y, x2 - x1, 0.6, couleur);
        end
        function lier(d, x, y, largeur, hauteur, but)
            % Un cadre qui mène à l'ancre BUT.
            cadre = [x, d.Hauteur - y - hauteur, x + largeur, d.Hauteur - y];
            d.Liens(end + 1) = struct('Page', d.Courante, 'Cadre', cadre, 'But', but);
        end
        function ancrer(d, nom, y)
            d.Ancres(end + 1) = struct('Nom', nom, 'Page', d.Courante, 'Y', d.Hauteur - y);
        end
        function signaler(d, texte, y)
            % Une ligne du plan du document.
            d.Signets(end + 1) = struct('Texte', texte, 'Page', d.Courante, ...
                                        'Y', d.Hauteur - y);
        end
        function l = mesurer(d, texte, police, taille)
            [octets, symbole] = d.coder(texte);
            l = sum(d.avances(octets, symbole, police)) * taille / 1000;
        end
        function lignes = couper(d, texte, police, taille, largeur)
            % Le texte en lignes qui tiennent dans LARGEUR : aux blancs et
            % après « / », « \ », « . », « _ », « , » si possible, sinon où il faut.
            lignes = {};
            texte = d.lisible(texte);
            while true
                [octets, symbole] = d.coder(texte);
                place = cumsum(d.avances(octets, symbole, police)) * taille / 1000;
                n = find(place > largeur + 1e-6, 1) - 1;
                if isempty(n)
                    lignes{end + 1} = texte; %#ok<AGROW>
                    return;
                end
                n = max(n, 1);
                coupe = find(ismember(texte(1:n), ' /\._,'), 1, 'last');
                if ~isempty(coupe) && coupe > n / 2
                    n = coupe;
                elseif n < numel(texte) && texte(n + 1) == ' '
                    n = n + 1;
                end
                lignes{end + 1} = texte(1:n); %#ok<AGROW>
                texte = texte(n + 1:end);
                if isempty(texte)
                    return;
                end
            end
        end
        function enregistrer(d, fichier, titre)
            d.ranger();
            n = numel(d.Pages);
            s = numel(d.Signets);
            % 1 le catalogue, 2 les pages, 3 le titre, 4 à 7 les polices,
            % 8 le plan, puis deux objets par page et un par signet.
            page = @(k) 7 + 2 * k;
            signet = @(k) 8 + 2 * n + k;
            objets = cell(1, 8 + 2 * n + s);
            plan = '';
            if s > 0
                plan = ' /Outlines 8 0 R /PageMode /UseOutlines';
            end
            objets{1} = ['<< /Type /Catalog /Pages 2 0 R /Lang (en)' plan ...
                         ' /ViewerPreferences << /DisplayDocTitle true >> >>'];
            objets{2} = sprintf('<< /Type /Pages /Count %d /Kids [%s] >>', n, ...
                                sprintf('%d 0 R ', arrayfun(page, 1:n)));
            instant = char(datetime('now', 'Format', 'yyyyMMddHHmmss'));
            objets{3} = sprintf('<< /Title %s /Producer (MatLibre) /CreationDate (D:%s) >>', ...
                                unicode(titre), instant);
            noms = {'Helvetica', 'Helvetica-Bold', 'Courier', 'Symbol'};
            for k = 1:4
                encodage = '';
                if k < 4
                    encodage = ' /Encoding /WinAnsiEncoding';
                end
                objets{3 + k} = ['<< /Type /Font /Subtype /Type1 /BaseFont /' noms{k} ...
                                 encodage ' >>'];
            end
            objets{8} = '<< /Type /Outlines /Count 0 >>';
            if s > 0
                objets{8} = sprintf(['<< /Type /Outlines /First %d 0 R /Last %d 0 R ' ...
                                     '/Count %d >>'], ...
                                    signet(1), signet(s), s);
            end
            polices = '/F1 4 0 R /F2 5 0 R /F3 6 0 R /F4 7 0 R';
            for k = 1:n
                notes = '';
                for l = d.Liens([d.Liens.Page] == k)
                    a = d.Ancres(find(strcmp({d.Ancres.Nom}, l.But), 1));
                    if ~isempty(a)
                        notes = [notes, sprintf(['<< /Type /Annot /Subtype /Link ' ...
                            '/Border [0 0 0] /Rect [%.2f %.2f %.2f %.2f] ' ...
                            '/Dest [%d 0 R /XYZ null %.2f null] >> '], ...
                            l.Cadre, page(a.Page), a.Y)]; %#ok<AGROW>
                    end
                end
                if ~isempty(notes)
                    notes = [' /Annots [' notes ']']; %#ok<AGROW>
                end
                objets{page(k)} = sprintf(['<< /Type /Page /Parent 2 0 R ' ...
                                           '/MediaBox [0 0 %.2f %.2f] ' ...
                                           '/Resources << /Font << %s >> >> ' ...
                                           '/Contents %d 0 R%s >>'], ...
                                          d.Largeur, d.Hauteur, polices, page(k) + 1, notes);
                objets{page(k) + 1} = sprintf('<< /Length %d >>\nstream\n%s\nendstream', ...
                                              numel(d.Pages{k}), d.Pages{k});
            end
            for k = 1:s
                voisins = '';
                if k > 1
                    voisins = sprintf(' /Prev %d 0 R', signet(k - 1));
                end
                if k < s
                    voisins = [voisins, sprintf(' /Next %d 0 R', signet(k + 1))]; %#ok<AGROW>
                end
                objets{signet(k)} = sprintf(['<< /Title %s /Parent 8 0 R%s ' ...
                                             '/Dest [%d 0 R /XYZ null %.2f null] >>'], ...
                                            unicode(d.Signets(k).Texte), voisins, ...
                                            page(d.Signets(k).Page), d.Signets(k).Y);
            end
            d.ecrireObjets(fichier, objets);
        end
    end
    methods (Access = private)
        function ranger(d)
            if d.Courante > 0
                d.Pages{d.Courante} = [d.Page{:} ''];
            end
        end
        function [octets, symbole] = coder(d, texte)
            codes = double(d.lisible(texte)) + 1;
            octets = d.Metriques.Code(codes);
            symbole = d.Metriques.Symbole(codes);
        end
        function texte = lisible(d, texte)
            % Les caractères que les polices n'ont pas, par leur code.
            texte = reshape(char(texte), 1, []);
            codes = double(texte);
            perdus = d.Metriques.Code(codes + 1) == 0;
            if ~any(perdus)
                return;
            end
            morceaux = num2cell(texte);
            k = 1;
            while k <= numel(codes)
                if perdus(k)
                    u = codes(k);
                    if u >= 55296 && u < 56320 && k < numel(codes) && ...
                            codes(k + 1) >= 56320 && codes(k + 1) < 57344
                        % Deux unités UTF-16 pour un seul caractère.
                        u = 65536 + (u - 55296) * 1024 + codes(k + 1) - 56320;
                        morceaux{k + 1} = '';
                        morceaux{k} = sprintf('U+%04X', u);
                        k = k + 1;
                    elseif u < 32 || u == 127
                        morceaux{k} = '?';
                    else
                        morceaux{k} = sprintf('U+%04X', u);
                    end
                end
                k = k + 1;
            end
            texte = [morceaux{:}];
        end
        function a = avances(d, octets, symbole, police)
            a = d.Metriques.Largeurs(police, octets + 1);
            a(symbole) = d.Metriques.Largeurs(4, octets(symbole) + 1);
            if police == 3
                % Une chasse fixe le reste : les colonnes tiennent.
                a = 600 * ceil(a / 600);
            end
        end
        function ecrireObjets(~, fichier, objets)
            n = numel(objets);
            tete = sprintf('%%PDF-1.4\n%%%s\n', char([226 227 207 211]));
            lot = cell(1, n);
            for k = 1:n
                lot{k} = sprintf('%d 0 obj\n%s\nendobj\n', k, objets{k});
            end
            places = numel(tete) + [0, cumsum(cellfun(@numel, lot))];
            fin = sprintf('xref\n0 %d\n0000000000 65535 f \n%s', n + 1, ...
                          sprintf('%010d 00000 n \n', places(1:n)));
            fin = [fin, sprintf(['trailer\n<< /Size %d /Root 1 0 R /Info 3 0 R >>\n' ...
                                 'startxref\n%d\n%%%%EOF\n'], n + 1, places(n + 1))];
            [f, message] = fopen(fichier, 'w');
            if f < 0
                error('MatLibre:unittest:ecriture', 'Unable to write the file ''%s'': %s', ...
                      fichier, message);
            end
            fermer = onCleanup(@() fclose(f)); %#ok<NASGU>
            % Un octet par caractère : aucun n'en demande deux ici.
            fwrite(f, uint8(double([tete, lot{:}, fin])), 'uint8');
        end
    end
end

function t = teinte(couleur)
    t = sprintf('%.3g %.3g %.3g', couleur);
end

function t = proteger(octets)
    % Une chaîne entre parenthèses, toute en ASCII.
    t = char(octets);
    if any(octets > 126 | octets == '(' | octets == ')' | octets == '\')
        morceaux = num2cell(t);
        for k = find(octets > 126 | octets == '(' | octets == ')' | octets == '\')
            morceaux{k} = sprintf('\\%03o', octets(k));
        end
        t = [morceaux{:}];
    end
end

function t = unicode(texte)
    % Une chaîne en UTF-16, pour le titre et le plan.
    codes = double(reshape(char(texte), 1, []));
    t = ['<FEFF', sprintf('%04X', codes), '>'];
end
