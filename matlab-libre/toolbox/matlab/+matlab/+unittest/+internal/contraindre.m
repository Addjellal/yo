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
    lignes = {};
    if ~isa(valeur, 'matlab.unittest.internal.ValeurParElement')
        ok = estSatisfaite(contrainte, valeur);
        if ~ok
            lignes = texteDe(contrainte, valeur);
        end
        return;
    end
    elements = valeur.elements();
    bons = false(1, numel(elements));
    for k = 1:numel(elements)
        bons(k) = estSatisfaite(contrainte, elements{k});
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
    fautifs = find(~bons);
    if ~isempty(fautifs)
        detail = texteDe(contrainte, elements{fautifs(1)});
        lignes = [lignes, {sprintf('--> Element %d:', fautifs(1))}, strcat({'    '}, detail)];
    end
end

function ok = estSatisfaite(contrainte, valeur)
    ok = contrainte.satisfiedBy(valeur);
    if ~(islogical(ok) && isscalar(ok))
        error('MatLibre:unittest:contrainte', ...
              'The satisfiedBy method must return a logical scalar.');
    end
end

function lignes = texteDe(contrainte, valeur)
    d = contrainte.getDiagnosticFor(valeur);
    texte = d.DiagnosticText;
    lignes = strsplit(char(texte), newline, 'CollapseDelimiters', false);
end
