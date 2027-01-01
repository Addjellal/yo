function sfnew(varargin)
%SFNEW Un modèle neuf qui contient un diagramme Stateflow vide.
%   SFNEW crée un modèle sans titre et y pose un bloc Chart vide.
%   SFNEW NOM donne son nom au modèle. SFNEW GENRE et SFNEW GENRE NOM
%   choisissent le diagramme : -MATLAB ou -M (par défaut) et -C pour le
%   langage d'action, -Mealy et -Moore pour la sémantique. Les arguments
%   sont des textes : SFNEW(GENRE,NOM) les prend dans des variables.
%
%   MatLibre n'a pas les tables de transitions (-STT) ni de vérité (-TT)
%   sous forme de blocs, et les refuse ; un diagramme Mealy ou Moore se
%   construit, mais ne se simule pas.
%
%   Le diagramme se garnit par l'API : FIND(SFROOT,...) rend son objet
%   STATEFLOW.CHART, et STATEFLOW.STATE, STATEFLOW.TRANSITION,
%   STATEFLOW.DATA... y ajoutent ce qu'il contient.
%
%   Exemple :
%      sfnew -C redresseur
%      ch = find(sfroot, '-isa', 'Stateflow.Chart', 'Path', 'redresseur/Chart');
%      ch.ActionLanguage                  % 'C'
%      close_system('redresseur', 0);
%
%   Voir aussi SFROOT, SFSAVE, STATEFLOW.CHART, NEW_SYSTEM, ADD_BLOCK.
    if nargin > 2 || ~all(cellfun(@(a) ischar(a) || (isstring(a) && isscalar(a)), varargin))
        error('Stateflow:sfnew:InvalidArguments', ...
              'Use SFNEW, SFNEW CHARTTYPE, SFNEW MODELNAME, or SFNEW CHARTTYPE MODELNAME.');
    end
    arguments_ = cellfun(@char, varargin, 'UniformOutput', false);
    genre = '-MATLAB';
    if ~isempty(arguments_) && strncmp(arguments_{1}, '-', 1)
        genre = arguments_{1};
        arguments_(1) = [];
    elseif numel(arguments_) > 1
        error('Stateflow:sfnew:InvalidArguments', ...
              'SFNEW CHARTTYPE MODELNAME: ''%s'' is not a chart type.', arguments_{1});
    end
    switch lower(genre)
        case {'-matlab', '-m'}
            reglage = {'ActionLanguage', 'MATLAB'};
        case '-c'
            reglage = {'ActionLanguage', 'C'};
        case {'-mealy', '-moore'}
            reglage = {'StateMachineType', genre(2:end)};
        case {'-stt', '-tt'}
            error('Stateflow:sfnew:UnsupportedChartType', ...
                  'MatLibre has no State Transition Table or Truth Table block.');
        otherwise
            error('Stateflow:sfnew:InvalidChartType', ...
                  ['''%s'' is not a chart type: use -MATLAB, -M, -C, -Mealy, -Moore, -STT, ' ...
                   'or -TT.'], genre);
    end
    if isempty(arguments_)
        arguments_ = {nomLibre()};
    end
    new_system(arguments_{1});
    h = add_block('sflib/Chart', [arguments_{1} '/Chart']);
    matlibre_sf_api('poser', h, 0, reglage{:});
end

% untitled, untitled1, untitled2... comme Simulink
function nom = nomLibre()
    nom = 'untitled';
    k = 0;
    while bdIsLoaded(nom) || exist([nom '.slx'], 'file') || exist([nom '.mdl'], 'file')
        k = k + 1;
        nom = sprintf('untitled%d', k);
    end
end
