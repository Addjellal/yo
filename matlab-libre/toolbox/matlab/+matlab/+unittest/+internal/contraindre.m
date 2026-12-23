function [ok, lignes] = contraindre(valeur, contrainte)
%CONTRAINDRE Une valeur satisfait-elle une contrainte de matlab.unittest ?
%   [OK, LIGNES] = matlab.unittest.internal.contraindre(VALEUR, C) : ce
%   qu'évalue verifyThat. LIGNES est le diagnostic, vide si OK. VALEUR
%   peut être AnyCellOf, EveryCellOf, AnyElementOf ou EveryElementOf : C
%   s'applique alors à chaque élément.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsTrue;
%      matlab.unittest.internal.contraindre(true, c)    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT.
    if ~isa(contrainte, 'matlab.unittest.constraints.Constraint')
        error('MatLibre:unittest:contrainte', ...
              'The constraint must be a matlab.unittest.constraints.Constraint.');
    end
    if ~isa(valeur, 'matlab.unittest.internal.ValeurParElement')
        [ok, lignes] = matlab.unittest.internal.evaluer(contrainte, valeur, false);
        return;
    end
    lignes = {};
    elements = valeur.elements();
    bons = false(1, numel(elements));
    details = cell(1, numel(elements));
    for k = 1:numel(elements)
        [bons(k), details{k}] = matlab.unittest.internal.evaluer(contrainte, elements{k}, false);
    end
    if valeur.Toutes
        ok = all(bons);
        raison = '--> At least one element does not satisfy the constraint.';
    else
        ok = any(bons);
        raison = '--> No element satisfies the constraint.';
    end
    if ok
        return;
    end
    nom = strsplit(class(valeur), '.');
    lignes = {[nom{end} ' failed.'], raison};
    fautif = find(~bons, 1);
    if ~isempty(fautif)
        lignes = [lignes, {sprintf('--> Element %d:', fautif)}, ...
                  strcat({'    '}, details{fautif})];
    end
end
