function sortie = matlibre_sl_fiche(action, varargin)
%MATLIBRE_SL_FICHE La fiche d'un modèle : ses dates, ses auteurs, sa version.
%   Un modèle de la session porte, comme dans Simulink, sa fiche (page
%   « Manage Model Versions and Specify Model Properties ») : Created et
%   Creator, posés par NEW_SYSTEM ; LastModifiedDate, LastModifiedBy et
%   ModelVersion, que chaque SAVE_SYSTEM pose ; ModelVersionFormat,
%   ModifiedDateFormat et ModifiedByFormat, qui disent comment. GET_PARAM
%   et SET_PARAM la lisent et la règlent, et elle voyage avec les réglages
%   du modèle dans les fichiers .slx et .m.
%
%   L'auteur est celui que dit la variable d'environnement USER, USERNAME,
%   LOGIN ou LOGNAME ; sans elles, il reste vide.
%
%   NOM = MATLIBRE_SL_FICHE('nom',TEXTE) rend l'écriture canonique d'un
%   réglage de la fiche, '' s'il n'en est pas un ; NOMS =
%   MATLIBRE_SL_FICHE('noms') les nomme tous. MODELE =
%   MATLIBRE_SL_FICHE('nouvelle',MODELE) pose une fiche neuve, MODELE =
%   MATLIBRE_SL_FICHE('enregistrer',MODELE) la met à jour pour un
%   enregistrement, MODELE = MATLIBRE_SL_FICHE('poser',MODELE,NOM,VALEUR) en
%   règle un, V = MATLIBRE_SL_FICHE('lire',MODELE,NOM) en lit un.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      m = matlibre_sl_fiche('nouvelle', new_system('boucle'));
%      matlibre_sl_fiche('lire', m, 'ModelVersion')       % '1.0'
%      m = matlibre_sl_fiche('enregistrer', m);
%      matlibre_sl_fiche('lire', m, 'ModelVersion')       % '1.1'
%
%   Voir aussi GET_PARAM, SET_PARAM, SAVE_SYSTEM, LOAD_SYSTEM, NEW_SYSTEM.
    switch char(action)
        case 'noms'
            sortie = fieldnames(defauts()).';
        case 'nom'
            noms = fieldnames(defauts());
            k = find(strcmpi(noms, char(varargin{1})), 1);
            sortie = '';
            if ~isempty(k)
                sortie = noms{k};
            end
        case 'nouvelle'
            sortie = varargin{1};
            sortie.parametres.Created = horodatage();
            sortie.parametres.Creator = utilisateur();
            sortie.parametres.ModelVersion = lire(sortie, 'ModelVersion');
        case 'lire'
            sortie = lire(varargin{:});
        case 'poser'
            sortie = poser(varargin{:});
        case 'enregistrer'
            sortie = enregistrer(varargin{1});
        otherwise
            error('Simulink:Commands:InvalidAction', 'Action inconnue : %s.', char(action));
    end
end

% Ce que vaut un réglage que le modèle ne porte pas ; une date, un auteur
% inconnus sont vides.
function d = defauts()
    d = struct('Created', '', 'Creator', '', 'LastModifiedBy', '', 'LastModifiedDate', '', ...
               'ModelVersion', '1.0', 'ModelVersionFormat', '%<AutoIncrement:1.0>', ...
               'ModifiedByFormat', '%<Auto>', 'ModifiedDateFormat', '%<Auto>');
end

function v = lire(modele, nom)
    d = defauts();
    v = d.(nom);
    if isfield(modele, 'parametres') && isfield(modele.parametres, nom)
        v = modele.parametres.(nom);
    end
end

function modele = poser(modele, nom, valeur)
    if isstring(valeur) && isscalar(valeur)
        valeur = char(valeur);
    end
    if ~ischar(valeur)
        error('Simulink:Commands:SetParamInvalidArgumentType', ...
              'Parameter %s of model ''%s'' must be a character vector.', nom, char(modele.nom));
    end
    modele.parametres.(nom) = valeur;
    if strcmp(nom, 'ModelVersion')
        % la version suivante part de celle-ci
        if ~isempty(regexp(valeur, '\d$', 'once'))
            valeur = ['%<AutoIncrement:' valeur '>'];
        end
        modele.parametres.ModelVersionFormat = valeur;
    end
end

% Un enregistrement : « incremented by one each time you save the model »,
% et l'étiquette %<Auto> remplacée par la date ou l'auteur. Un format sans
% étiquette se recopie tel quel.
function modele = enregistrer(modele)
    format = lire(modele, 'ModelVersionFormat');
    jetons = regexp(format, '^(.*)%<AutoIncrement:(.*?)(\d+)>(.*)$', 'tokens', 'once');
    version = format;
    if ~isempty(jetons)
        numero = sprintf('%s%d', jetons{2}, str2double(jetons{3}) + 1);
        version = [jetons{1} numero jetons{4}];
        format = [jetons{1} '%<AutoIncrement:' numero '>' jetons{4}];
    end
    modele.parametres.ModelVersion = version;
    modele.parametres.ModelVersionFormat = format;
    modele.parametres.LastModifiedDate = strrep(lire(modele, 'ModifiedDateFormat'), '%<Auto>', ...
                                                horodatage());
    qui = utilisateur();
    if ~isempty(qui)
        modele.parametres.LastModifiedBy = strrep(lire(modele, 'ModifiedByFormat'), ...
                                                  '%<Auto>', qui);
    end
end

function t = horodatage()
    t = datestr(now, 'ddd mmm dd HH:MM:SS yyyy');
end

function qui = utilisateur()
    qui = '';
    for variable = {'USER', 'USERNAME', 'LOGIN', 'LOGNAME'}
        if isempty(qui)
            qui = getenv(variable{1});
        end
    end
end
