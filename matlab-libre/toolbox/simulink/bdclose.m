function bdclose(nom)
%BDCLOSE Ferme un modèle, ou tous.
%   BDCLOSE(NOM) retire du registre le modèle nommé. BDCLOSE('all') les
%   retire tous. BDCLOSE() sans argument ferme le dernier ouvert.
%
%   Fermer ne détruit pas la valeur : la variable qui porte le modèle
%   reste, et un nouvel OPEN_SYSTEM le rouvre. C'est le registre de la
%   session qui se vide, celui que lisent GCS et BDISLOADED.
%   Les rappels de fermeture du modèle et de ses blocs s'exécutent.
%
%   Exemple :
%      m = new_system('essai');
%      open_system(m);
%      bdclose('essai');
%      bdIsLoaded('essai')              % faux
%
%   Voir aussi CLOSE_SYSTEM, OPEN_SYSTEM, BDISLOADED, GCS.
    if nargin < 1
        nom = matlibre_sl_ouverts('dernier');
        if isempty(nom)
            return
        end
    end
    nom = char(nom);
    if strcmpi(nom, 'all')
        for ouvert = matlibre_sl_ouverts('noms')
            fermer(ouvert{1});
        end
        matlibre_sl_ouverts('vider');
        return
    end
    fermer(nom);
end

% Les rappels d'un modèle, autour de sa fermeture ; celui qui échoue
% n'empêche pas de fermer.
function fermer(nom)
    modele = [];
    if matlibre_sl_ouverts('connu', nom)
        modele = matlibre_sl_ouverts('lire', nom);
        executer('fermer', modele);
    end
    matlibre_sl_ouverts('retirer', nom);
    matlibre_sl_espace('oublier', nom);
    if ~isempty(modele)
        executer('detruire', modele);
    end
end

function executer(action, modele)
    try
        matlibre_sl_rappel(action, modele);
    catch err
        warning(err.identifier, '%s', err.message);
    end
end
