function tests = invalideTest
%INVALIDETEST Fichier de tests en fonctions dont la fonction principale echoue.
%   Pour test_unittest : runtests le signale par un avertissement, ou par
%   une erreur avec InvalidFileFoundAction="error", et matlibre --test
%   echoue.
%
%   Exemple :
%      % runtests('invalides')   % avertit
error('essai:principale', 'pas de tests ici');
tests = functiontests(localfunctions);
end

function testUn(testCase)
verifyTrue(testCase, true);
end
