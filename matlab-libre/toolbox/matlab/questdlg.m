function reponse = questdlg(question, titre, varargin)
%QUESTDLG Boîte de question à boutons.
%   R = QUESTDLG(QUESTION) ouvre une boîte modale à trois boutons, Yes, No
%   et Cancel, et rend le libellé du bouton cliqué ; Entrée choisit le
%   bouton par défaut, Yes ; fermer la boîte ou Échap rend ''.
%   R = QUESTDLG(QUESTION,TITRE) lui donne un titre.
%   R = QUESTDLG(QUESTION,TITRE,DEFAUT) choisit le bouton par défaut.
%   R = QUESTDLG(QUESTION,TITRE,B1,B2,DEFAUT) n'a que deux boutons ;
%   R = QUESTDLG(QUESTION,TITRE,B1,B2,B3,DEFAUT), trois boutons nommés.
%   Une structure OPTS (champs Default et Interpreter) peut tenir lieu de
%   DEFAUT. Un DEFAUT qui ne nomme aucun bouton rend Entrée sans effet.
%
%   Dans le bureau, c'est une vraie boîte. Dans une console dont l'entrée
%   est un terminal, la question se pose au clavier ; sans l'un ni
%   l'autre (script en lot), QUESTDLG lève MatLibre:dialog:NoDisplay
%   plutôt que d'inventer une réponse.
%
%   Exemple :
%      try
%          r = questdlg('Continuer ?', 'Confirmation', 'Oui', 'Non', 'Oui');
%      catch e
%          e.identifier                % sans bureau ni terminal
%      end
%
%   Voir aussi INPUTDLG, LISTDLG, MSGBOX, ERRORDLG.
    if nargin < 1
        question = '';
    end
    if nargin < 2 || isempty(titre)
        titre = ' ';
    end
    boutons = {'Yes', 'No', 'Cancel'};
    defaut = 'Yes';
    args = varargin;
    if ~isempty(args) && isstruct(args{end})
        opts = args{end};
        if ~isfield(opts, 'Default') || ~isfield(opts, 'Interpreter')
            error('MATLAB:questdlg:InvalidOptions', ...
                  'The options structure must have both Default and Interpreter fields.');
        end
        args{end} = opts.Default;
    end
    switch numel(args)
        case 0
        case 1
            defaut = char(args{1});
        case 3
            boutons = {char(args{1}), char(args{2})};
            defaut = char(args{3});
        case 4
            boutons = {char(args{1}), char(args{2}), char(args{3})};
            defaut = char(args{4});
        otherwise
            error('MATLAB:questdlg:InvalidInputs', 'Wrong number of arguments.');
    end
    lignes = cellstr(string(question));
    if matlibre_avec_bureau()
        demande = struct('Genre', 'question', 'Titre', char(titre), ...
                         'Textes', {lignes}, 'Boutons', {boutons}, 'Defaut', defaut);
        r = matlibre_dialogue(demande);
        if r.Annule
            reponse = '';
        else
            reponse = r.Textes{1};
        end
        return;
    end
    matlibre_exiger_terminal('QUESTDLG');
    fprintf('\n--- %s ---\n%s\n', strtrim(char(titre)), strjoin(lignes, newline));
    for k = 1:numel(boutons)
        fprintf('  %d. %s\n', k, boutons{k});
    end
    saisie = strtrim(input(sprintf('Choice [%s]: ', defaut), 's'));
    reponse = '';
    if isempty(saisie)
        if any(strcmp(defaut, boutons))
            reponse = defaut;
        end
        return;
    end
    numero = str2double(saisie);
    if ~isnan(numero) && numero >= 1 && numero <= numel(boutons) && numero == fix(numero)
        reponse = boutons{numero};
        return;
    end
    trouve = find(strcmpi(saisie, boutons), 1);
    if ~isempty(trouve)
        reponse = boutons{trouve};
    end
end
