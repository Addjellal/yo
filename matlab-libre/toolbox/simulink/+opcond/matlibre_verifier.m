function matlibre_verifier(op, nom)
%OPCOND.MATLIBRE_VERIFIER Un point de fonctionnement, et un seul.
%   OPCOND.MATLIBRE_VERIFIER(OP,NOM) est une erreur, au nom de la fonction
%   NOM, si OP n'est pas un point, une spécification ou un rapport.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      opcond.matlibre_verifier(operpoint(new_system('m')), 'GETXU');
%
%   Voir aussi GETXU, SETXU.
    if ~(isa(op, 'opcond.OperatingPoint') || isa(op, 'opcond.OperatingSpec') || ...
         isa(op, 'opcond.OperatingReport')) || ~isscalar(op)
        error('Simulink:Linearize:OperatingPointExpected', ...
              '%s requires one operating point, specification, or report.', nom);
    end
end
