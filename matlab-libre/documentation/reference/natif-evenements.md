# evenements

Fonctions natives du groupe `evenements`.

## `addlistener`

```
ADDLISTENER  Écouteur d'un événement, lié à sa source.
    EL = ADDLISTENER(SOURCE,'Événement',RAPPEL) crée un écouteur que
    notify(SOURCE,'Événement') appelle : RAPPEL(source, données), les
    données étant un event.EventData (ou une sous-classe) dont Source est
    l'objet et EventName l'événement. SOURCE est un objet d'une classe
    poignée qui déclare l'événement dans son bloc events.
    EL = ADDLISTENER(SOURCE,PROPRIETE,'PostSet',RAPPEL) ecoute une
    propriété SetObservable (PreSet, PostSet) ou GetObservable (PreGet,
    PostGet) : RAPPEL(propriété, données) recoit la propriété (son nom
    dans Name) et un event.PropertyEvent (AffectedObject).

    L'écouteur vit autant que la source : effacer EL ne le détruit pas.
    EL.Enabled = false le suspend ; delete(EL) le retire. Un rappel qui
    déclenche son propre événement n'est pas rappele (Recursive).

    Syntaxe
       el = addlistener(source, evenement, rappel)
       el = addlistener(source, propriete, evenementPropriete, rappel)
       el = source.addlistener(evenement, rappel)

    Exemples
       % Dans le fichier Bascule.m :
       %    classdef Bascule < handle
       %        events
       %            Change
       %        end
       %    end
       % puis :
       %    b = Bascule;
       %    el = addlistener(b, 'Change', @(src, ev) disp(ev.EventName));
       %    notify(b, 'Change')          % affiche Change
       class(event.listener.empty)        % 'event.listener'

    Voir aussi LISTENER, NOTIFY, EVENT.LISTENER, EVENT.EVENTDATA.
```

## `listener`

```
LISTENER  Écouteur d'un événement, non lié à sa source.
    EL = LISTENER(SOURCE,'Événement',RAPPEL) et EL = LISTENER(SOURCE,
    PROPRIETE,'PostSet',RAPPEL) font comme addlistener, mais l'écouteur
    ne vit que tant qu'on garde EL : « clear el » le fait taire.

    Syntaxe
       el = listener(source, evenement, rappel)
       el = listener(source, propriete, evenementPropriete, rappel)

    Exemples
       % b = Bascule; el = listener(b, 'Change', @(s, e) disp('vu'));
       % notify(b, 'Change')     % affiche vu
       % clear el
       % notify(b, 'Change')     % n'affiche rien
       class(event.listener.empty)      % 'event.listener'

    Voir aussi ADDLISTENER, NOTIFY, EVENT.LISTENER.
```

## `matlibre_ecouteur`

```
MATLIBRE_ECOUTEUR  Inscrit ou retire un écouteur (interne).
    MATLIBRE_ECOUTEUR('inscrire',EL) inscrit l'écouteur EL auprès de sa
    source ; c'est ce que fait le constructeur d'event.listener.
    MATLIBRE_ECOUTEUR('retirer',EL) le retire ; c'est ce que fait
    delete(EL). MATLIBRE_ECOUTEUR('source',EL) rend sa source dans une
    cellule, vide si elle a disparu. MATLIBRE_ECOUTEUR('ecoute',SRC,EV) dit
    si un écouteur actif attend l'événement EV de SRC (event.hasListener).

    Fonction interne à MatLibre : elle n'existe pas dans MATLAB.

    Syntaxe
       matlibre_ecouteur('inscrire', el)
       matlibre_ecouteur('retirer', el)
       source = matlibre_ecouteur('source', el)
       oui = matlibre_ecouteur('ecoute', source, evenement)

    Exemples
       el = event.listener;             % sans source : rien à inscrire
       isvalid(el)                      % true

    Voir aussi ADDLISTENER, EVENT.LISTENER.
```

## `notify`

```
NOTIFY  Déclenche un événement et appelle ses écouteurs.
    NOTIFY(SOURCE,'Événement') appelle, dans l'ordre où ils ont été
    créés, les écouteurs de l'événement sur SOURCE, en leur passant un
    event.EventData. NOTIFY(SOURCE,'Événement',DONNEES) passe DONNEES,
    une sous-classe d'event.EventData, dont notify pose Source et
    EventName. Une erreur dans un rappel s'écrit en avertissement et
    n'empêche pas les autres rappels.

    Syntaxe
       notify(source, evenement)
       notify(source, evenement, donnees)
       source.notify(evenement)

    Exemples
       % Dans une méthode d'une classe poignée qui déclare Change :
       %    notify(obj, 'Change');
       d = event.EventData;
       isempty(d.EventName)             % true : notify la remplit

    Voir aussi ADDLISTENER, LISTENER, EVENT.EVENTDATA.
```

