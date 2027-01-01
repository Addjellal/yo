function h = allBlockDiagrams(genre)
%ALLBLOCKDIAGRAMS Les poignées des diagrammes chargés.
%   H = SIMULINK.ALLBLOCKDIAGRAMS rend la colonne des poignées des modèles
%   et des bibliothèques chargés ; SIMULINK.ALLBLOCKDIAGRAMS('model') ne
%   rend que les modèles, SIMULINK.ALLBLOCKDIAGRAMS('library') que les
%   bibliothèques.
%
%   Exemple :
%      new_system('diagrammeA');
%      new_system('bibliothequeA', 'Library');
%      getfullname(Simulink.allBlockDiagrams('library'))   % 'bibliothequeA'
%      close_system('diagrammeA', 0);
%      close_system('bibliothequeA', 0);
%
%   Voir aussi FIND_SYSTEM, BDROOT, BDISLOADED.
    if nargin > 0
        if ~(ischar(genre) || (isstring(genre) && isscalar(genre))) || ...
           ~any(strcmpi(char(genre), {'model', 'library'}))
            error('Simulink:Commands:InvalidBlockDiagramType', ...
                  'SIMULINK.ALLBLOCKDIAGRAMS(GENRE) : GENRE vaut ''model'' ou ''library''.');
        end
        genre = lower(char(genre));
    else
        genre = '';
    end
    noms = matlibre_sl_ouverts('noms');
    h = zeros(0, 1);
    for k = 1:numel(noms)
        if isempty(genre) || strcmpi(get_param(noms{k}, 'BlockDiagramType'), genre)
            h(end + 1, 1) = get_param(noms{k}, 'Handle'); %#ok<AGROW>
        end
    end
end
