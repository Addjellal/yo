function [ok, lignes] = evaluer(contrainte, valeur, nie)
%EVALUER Une contrainte et son diagnostic, d'une seule évaluation.
%   [OK, LIGNES] = matlab.unittest.internal.evaluer(C, VALEUR, NIE) : OK
%   dit si VALEUR satisfait C, ou ~C si NIE ; LIGNES est le diagnostic de
%   l'échec, vide si OK. Une contrainte qui lance une fonction (Throws,
%   Eventually) ne la lance qu'une fois, et C1 & C2 s'arrête, pour le
%   diagnostic comme pour la réponse, à la condition qui a décidé.
%
%   Exemple :
%      c = matlab.unittest.constraints.HasLength(2);
%      matlab.unittest.internal.evaluer(c, [1 2], true)    % 0
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT.
    lignes = {};
    if isa(contrainte, 'matlab.unittest.internal.ContrainteComposee')
        if strcmp(contrainte.Genre, 'not')
            [ok, lignes] = matlab.unittest.internal.evaluer(contrainte.Conditions{1}, valeur, ...
                                                            ~nie);
            return;
        end
        % ~(C1 & C2) se lit ~C1 | ~C2, et de même pour |.
        toutes = strcmp(contrainte.Genre, 'and') ~= nie;
        fautives = {};
        for k = 1:2
            [bonne, detail] = matlab.unittest.internal.evaluer(contrainte.Conditions{k}, ...
                                                               valeur, nie);
            if bonne && ~toutes
                ok = true;
                return;
            elseif ~bonne
                fautives{end + 1} = detail; %#ok<AGROW>
                if toutes
                    break;
                end
            end
        end
        ok = isempty(fautives);
        if ~ok
            noms = {'OrConstraint failed.', 'AndConstraint failed.'};
            lignes = noms(1 + toutes);
            for k = 1:numel(fautives)
                lignes = [lignes, {['--> ' fautives{k}{1}]}, ...
                          strcat({'    '}, fautives{k}(2:end))]; %#ok<AGROW>
            end
        end
    elseif isa(contrainte, 'matlab.unittest.internal.ContrainteSimple') || ...
            isa(contrainte, 'matlab.unittest.internal.ContrainteSeule')
        [ok, detail] = matlab.unittest.internal.evaluerContrainte(contrainte, valeur, nie);
        ok = ok ~= nie;
        if ~ok
            lignes = detail;
        end
    else
        ok = contrainte.satisfiedBy(valeur);
        if ~(islogical(ok) && isscalar(ok))
            error('MatLibre:unittest:contrainte', ...
                  'The satisfiedBy method must return a logical scalar.');
        end
        ok = ok ~= nie;
        if ok
            return;
        end
        if nie
            diagnostic = contrainte.diagnosticNie(valeur);
        else
            diagnostic = contrainte.getDiagnosticFor(valeur);
        end
        lignes = matlab.unittest.internal.verifier('texteDiagnostic', {diagnostic}, 0);
        lignes = lignes{1};
    end
end
