function tests = enFonctionsTest
%ENFONCTIONSTEST Fichier de tests ecrits en fonctions (functiontests).
%   Pour test_unittest : MatLibre ne sait pas le lancer ; runtests le
%   signale par un avertissement, ou par une erreur avec
%   InvalidFileFoundAction="error", et matlibre --test echoue.
%
%   Exemple :
%      % runtests('enfonctions')   % avertit, puis lance testVoisinEssai
tests = functiontests(localfunctions);
end

function testUn(testCase)
verifyTrue(testCase, true);
end
