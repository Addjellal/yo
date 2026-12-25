function fixations = fixationsDe(classe, dossier)
%FIXATIONSDE Les fixations partagées que demande une classe (interne).
%   FIXATIONS = matlab.unittest.internal.fixationsDe(CLASSE, DOSSIER) évalue
%   l'attribut SharedTestFixtures de CLASSE et de ses superclasses, DOSSIER
%   étant le dossier courant, et en rend le tableau.
%
%   Exemple :
%      isempty(matlab.unittest.internal.fixationsDe('matlab.unittest.TestCase', pwd))   % 1
%
%   Voir aussi MATLAB.UNITTEST.FIXTURES.FIXTURE, MATLAB.UNITTEST.TEST.
    fixations = matlab.unittest.fixtures.Fixture.empty(1, 0);
    if isfolder(dossier)
        avant = pwd;
        revenir = onCleanup(@() cd(avant)); %#ok<NASGU>
        cd(dossier);
    end
    demandees = matlibre_fixationsTest(classe);
    for k = 1:numel(demandees)
        if ~isa(demandees{k}, 'matlab.unittest.fixtures.Fixture')
            error('MatLibre:unittest:fixationsPartagees', ...
                  ['The SharedTestFixtures attribute of class ''%s'' must contain ' ...
                   'matlab.unittest.fixtures.Fixture objects.'], classe);
        end
        fixations = [fixations, reshape(demandees{k}, 1, [])]; %#ok<AGROW>
    end
end
