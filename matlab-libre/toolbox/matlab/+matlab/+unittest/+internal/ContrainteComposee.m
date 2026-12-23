classdef ContrainteComposee < matlab.unittest.constraints.BooleanConstraint
%CONTRAINTECOMPOSEE Ce que rendent C1 & C2, C1 | C2 et ~C.
%   Genre vaut 'and', 'or' ou 'not', Conditions les contraintes reliées.
%   ~(C1 & C2) se lit ~C1 | ~C2, et de même pour |.
%
%   Exemple :
%      c = ~matlab.unittest.constraints.IsEmpty;
%      c.satisfiedBy(5)    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.BOOLEANCONSTRAINT.
    properties (SetAccess = immutable)
        Genre
        Conditions
    end
    methods
        function c = ContrainteComposee(genre, conditions)
            for k = 1:numel(conditions)
                if ~isa(conditions{k}, 'matlab.unittest.constraints.BooleanConstraint')
                    error('MatLibre:unittest:contrainte', ...
                          'The operators &, | and ~ combine BooleanConstraint objects.');
                end
            end
            c.Genre = genre;
            c.Conditions = conditions;
        end
        function tf = satisfiedBy(c, valeur)
            tf = c.Conditions{1}.satisfiedBy(valeur);
            switch c.Genre
                case 'and'
                    tf = tf && c.Conditions{2}.satisfiedBy(valeur);
                case 'or'
                    tf = tf || c.Conditions{2}.satisfiedBy(valeur);
                otherwise
                    tf = ~tf;
            end
        end
        function diagnostic = getDiagnosticFor(c, valeur)
            if strcmp(c.Genre, 'not')
                diagnostic = c.Conditions{1}.diagnosticNie(valeur);
                return;
            end
            fautives = {};
            for k = 1:2
                if ~c.Conditions{k}.satisfiedBy(valeur)
                    fautives{end + 1} = c.Conditions{k}.getDiagnosticFor(valeur); %#ok<AGROW>
                end
            end
            diagnostic = reunir(c.Genre, fautives);
        end
    end
    methods (Access = protected)
        function diagnostic = getNegativeDiagnosticFor(c, valeur)
            if strcmp(c.Genre, 'not')
                diagnostic = c.Conditions{1}.getDiagnosticFor(valeur);
                return;
            end
            fautives = {};
            for k = 1:2
                if c.Conditions{k}.satisfiedBy(valeur)
                    fautives{end + 1} = c.Conditions{k}.diagnosticNie(valeur); %#ok<AGROW>
                end
            end
            genres = {'or', 'and'};
            diagnostic = reunir(genres{1 + strcmp(c.Genre, 'or')}, fautives);
        end
    end
end

function d = reunir(genre, fautives)
% « AndConstraint failed. », puis le diagnostic de chaque condition qui
% manque, en retrait.
    noms = {'AndConstraint failed.', 'OrConstraint failed.'};
    texte = noms{1 + strcmp(genre, 'or')};
    for k = 1:numel(fautives)
        lignes = strsplit(char(fautives{k}.DiagnosticText), newline, 'CollapseDelimiters', false);
        texte = [texte, newline, '--> ', strjoin(lignes, [newline '    '])]; %#ok<AGROW>
    end
    d = matlab.automation.diagnostics.StringDiagnostic(texte);
end
