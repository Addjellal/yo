function reponses = inputdlg(invites, titre, tailles, defauts, options)
%INPUTDLG Boîte de saisie.
%   R = INPUTDLG(INVITES) ouvre une boîte modale à un champ par invite et
%   rend les textes saisis dans une cellule colonne, de haut en bas ;
%   Cancel rend une cellule vide, {}. L'invite par défaut est 'Input:'.
%   R = INPUTDLG(INVITES,TITRE) lui donne un titre.
%   R = INPUTDLG(INVITES,TITRE,TAILLES) règle la hauteur des champs, en
%   lignes : un scalaire pour tous, un vecteur par champ, ou [hauteur
%   largeur] ; une hauteur de 1 ne permet qu'une ligne.
%   R = INPUTDLG(INVITES,TITRE,TAILLES,DEFAUTS) remplit les champs ;
%   DEFAUTS a autant d'éléments que INVITES.
%   R = INPUTDLG(...,OPTIONS) : 'on', ou une structure (Resize,
%   WindowStyle, Interpreter), acceptés.
%
%   Dans le bureau, c'est une vraie boîte. Dans une console dont l'entrée
%   est un terminal, les questions se posent au clavier, une réponse vide
%   gardant la valeur par défaut ; sans l'un ni l'autre (script en lot),
%   INPUTDLG lève MatLibre:dialog:NoDisplay plutôt que de rendre des
%   réponses que personne n'a données.
%
%   Exemple :
%      try
%          r = inputdlg({'Nom', 'Âge'}, 'Fiche', 1, {'', '30'});
%      catch e
%          e.identifier                % sans bureau ni terminal
%      end
%
%   Voir aussi QUESTDLG, LISTDLG, INPUT, STR2DOUBLE.
    if nargin < 1
        invites = {'Input:'};
    end
    if isempty(invites)
        % Aucune invite : rien à demander, aucune réponse.
        reponses = {};
        return;
    end
    invites = cellstr(string(invites));
    invites = invites(:);
    if nargin < 2 || isempty(titre)
        titre = '';
    end
    if nargin < 3 || isempty(tailles)
        tailles = 1;
    end
    if nargin < 4 || isempty(defauts)
        defauts = repmat({''}, numel(invites), 1);
    end
    defauts = cellstr(string(defauts));
    if numel(defauts) ~= numel(invites)
        error('MATLAB:inputdlg:InvalidDefaultInput', ...
              'Default Answer must be a cell array with the same number of elements as Prompt.');
    end
    if nargin >= 5 && ~(ischar(options) || isstring(options) || isstruct(options))
        error('MATLAB:inputdlg:InvalidOptions', 'Options must be ''on'' or a structure.');
    end
    % Un scalaire pour tous ; [hauteur largeur] pour tous ; un vecteur d'une
    % hauteur par champ ; une matrice m x 2, une ligne par champ.
    % Avec deux champs, une ligne de deux nombres se lit [hauteur largeur].
    if isscalar(tailles)
        hauteurs = repmat(tailles, numel(invites), 1);
    elseif isequal(size(tailles), [1 2])
        hauteurs = repmat(tailles(1), numel(invites), 1);
    elseif isvector(tailles) && numel(tailles) == numel(invites)
        hauteurs = tailles(:);
    else
        hauteurs = tailles(:, 1);
    end
    if matlibre_avec_bureau()
        demande = struct('Genre', 'saisie', 'Titre', char(titre), ...
                         'Textes', {invites'}, 'Valeurs', {defauts(:)'}, ...
                         'Lignes', hauteurs(:)');
        r = matlibre_dialogue(demande);
        if r.Annule
            reponses = {};
        else
            reponses = r.Textes(:);
        end
        return;
    end
    matlibre_exiger_terminal('INPUTDLG');
    if ~isempty(titre)
        fprintf('\n--- %s ---\n', char(titre));
    end
    reponses = cell(numel(invites), 1);
    for k = 1:numel(invites)
        defaut = defauts{k};
        if isempty(defaut)
            question = sprintf('%s ', invites{k});
        else
            question = sprintf('%s [%s] ', invites{k}, defaut);
        end
        reponse = input(question, 's');
        if isempty(reponse)
            reponse = defaut;
        end
        reponses{k} = reponse;
    end
end
