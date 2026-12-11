function [indices, choisi] = listdlg(varargin)
%LISTDLG Boîte de choix dans une liste.
%   [INDX,TF] = LISTDLG('ListString',LISTE) ouvre une boîte modale qui
%   montre LISTE (une cellule de textes ou un tableau de chaînes) avec les
%   boutons Select all, Cancel et OK. INDX rend les indices choisis et TF
%   vaut 1 ; Cancel, Échap ou la croix rendent INDX vide et TF à 0.
%   Couples nom-valeur : 'PromptString' (texte au-dessus de la liste),
%   'SelectionMode' ('multiple' par défaut, ou 'single', qui retire
%   Select all), 'ListSize' ([160 300] pixels), 'InitialValue' (1),
%   'Name' (le titre), 'OKString' ('OK'), 'CancelString' ('Cancel').
%
%   Dans le bureau, c'est une vraie boîte. Dans une console dont l'entrée
%   est un terminal, le choix se fait au clavier (numéros séparés par des
%   blancs) ; sans l'un ni l'autre, LISTDLG lève MatLibre:dialog:NoDisplay.
%
%   Exemple :
%      try
%          [i, ok] = listdlg('ListString', {'rouge', 'vert'}, ...
%                            'SelectionMode', 'single');
%      catch e
%          e.identifier                % sans bureau ni terminal
%      end
%
%   Voir aussi QUESTDLG, INPUTDLG, UICONTROL.
    liste = {};
    invite = '';
    multiple = true;
    taille = [160 300];
    initiales = 1;
    titre = '';
    libelleOK = 'OK';
    libelleAnnuler = 'Cancel';
    if mod(numel(varargin), 2) ~= 0
        error('MATLAB:listdlg:PairedArgs', 'Invalid parameter/value pair arguments.');
    end
    for k = 1:2:numel(varargin)
        nom = lower(char(varargin{k}));
        v = varargin{k + 1};
        switch nom
            case 'liststring'
                liste = cellstr(string(v));
            case 'promptstring'
                invite = strjoin(cellstr(string(v)), newline);
            case 'selectionmode'
                multiple = strcmpi(v, 'multiple');
            case 'listsize'
                taille = double(v);
            case 'initialvalue'
                initiales = double(v);
            case 'name'
                titre = char(v);
            case 'okstring'
                libelleOK = char(v);
            case 'cancelstring'
                libelleAnnuler = char(v);
            otherwise
                error('MATLAB:listdlg:UnknownParameter', 'Unknown parameter name ''%s''.', ...
                      char(varargin{k}));
        end
    end
    if isempty(liste)
        error('MATLAB:listdlg:NoListString', 'ListString parameter is required.');
    end
    liste = liste(:)';
    if matlibre_avec_bureau()
        demande = struct('Genre', 'liste', 'Titre', titre, 'Textes', {liste}, ...
                         'Invite', invite, 'Multiple', multiple, ...
                         'Initiales', initiales(:)', 'Taille', taille, ...
                         'Boutons', {{libelleOK, libelleAnnuler}});
        r = matlibre_dialogue(demande);
        if r.Annule
            indices = [];
            choisi = 0;
        else
            indices = r.Indices;
            choisi = 1;
        end
        return;
    end
    matlibre_exiger_terminal('LISTDLG');
    if ~isempty(titre)
        fprintf('\n--- %s ---\n', titre);
    end
    if ~isempty(invite)
        fprintf('%s\n', invite);
    end
    for k = 1:numel(liste)
        fprintf('  %d. %s\n', k, liste{k});
    end
    saisie = strtrim(input(sprintf('Choice [%s]: ', num2str(initiales)), 's'));
    if isempty(saisie)
        indices = initiales;
    else
        indices = str2num(saisie); %#ok<ST2NM>
    end
    indices = unique(indices(indices >= 1 & indices <= numel(liste) & indices == fix(indices)));
    if ~multiple && numel(indices) > 1
        indices = indices(1);
    end
    choisi = double(~isempty(indices));
    if isempty(indices)
        indices = [];
    end
end
