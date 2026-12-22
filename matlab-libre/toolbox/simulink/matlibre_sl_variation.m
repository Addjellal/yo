function r = matlibre_sl_variation(action, varargin)
%MATLIBRE_SL_VARIATION Les valeurs que prennent les paramètres d'un modèle.
%   G = MATLIBRE_SL_VARIATION('grille',PARAM) rend les dimensions de la
%   grille que donne PARAM, un tableau de structures à champs Name et Value ;
%   [1 1] s'il est vide. Toutes doivent avoir les mêmes.
%   R = MATLIBRE_SL_VARIATION('poser',MODELE,PARAM,K) donne à chaque
%   variable sa K-ième valeur, dans l'espace du modèle si elle y est, dans
%   l'espace de travail sinon. MATLIBRE_SL_VARIATION('retablir',R) leur
%   rend ensuite la valeur d'avant.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      p = struct('Name', 'gainEssai', 'Value', [1 2 3]);
%      matlibre_sl_variation('grille', p)          % [1 3]
%
%   Voir aussi FINDOP, LINEARIZE.
    if strcmp(action, 'grille')
        r = [1 1];
        P = varargin{1};
        for k = 1:numel(P)
            if ~(ischar(P(k).Name) || isstring(P(k).Name)) || ~isnumeric(P(k).Value) || ...
               isempty(P(k).Value)
                error('Simulink:Linearize:InvalidParameterVariation', ...
                      ['A parameter variation has a field Name, the name of a variable, and a ' ...
                       'field Value, an array of numbers.']);
            end
            if k > 1 && ~isequal(size(P(k).Value), r)
                error('Simulink:Linearize:InvalidParameterVariation', ...
                      'The values of all parameters must have the same dimensions.');
            end
            r = size(P(k).Value);
        end
        return
    end
    if strcmp(action, 'retablir')
        retablir(varargin{1}.espace, varargin{1}.anciennes);
        return
    end
    [modele, P, k] = varargin{:};
    espace = [];
    if ~isstruct(modele)
        espace = get_param(char(modele), 'ModelWorkspace');
    end
    anciennes = {};
    for j = 1:numel(P)
        nom = char(P(j).Name);
        variable = regexp(nom, '^[A-Za-z]\w*', 'match', 'once');
        dansModele = ~isempty(espace) && hasVariable(espace, variable);
        if dansModele
            v = getVariable(espace, variable);
        elseif ~isempty(variable) && evalin('base', sprintf('exist(''%s'', ''var'')', variable))
            v = evalin('base', variable);
        else
            retablir(espace, anciennes);
            error('Simulink:Linearize:InvalidParameterVariation', ...
                  'Parameter ''%s'' names no variable of the model or of the workspace.', nom);
        end
        anciennes(end + 1, :) = {variable, v, dansModele}; %#ok<AGROW>
        matlibre_valeur_a_poser = P(j).Value(k);
        try
            eval(sprintf('v%s = matlibre_valeur_a_poser;', nom(numel(variable) + 1:end)));
        catch err
            retablir(espace, anciennes);
            rethrow(err)
        end
        if dansModele
            assignin(espace, variable, v);
        else
            assignin('base', variable, v);
        end
    end
    r = struct('espace', {espace}, 'anciennes', {anciennes});
end

function retablir(espace, anciennes)
    for j = size(anciennes, 1):-1:1
        if anciennes{j, 3}
            assignin(espace, anciennes{j, 1}, anciennes{j, 2});
        else
            assignin('base', anciennes{j, 1}, anciennes{j, 2});
        end
    end
end
