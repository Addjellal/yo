classdef EchecsAjoutesEssai < matlab.unittest.TestCase
% onFailure : un diagnostic qui ne s'évalue que si le test échoue.
    methods (Test)
        function passe(tc), tc.onFailure(@noter); tc.verifyTrue(true); end
        function echoue(tc), tc.onFailure('le contexte'); tc.verifyTrue(false); end
        function erreur(tc), tc.onFailure(@noter); error('essai:e', 'cassé'); end
        function filtre(tc), tc.onFailure(@noter); tc.assumeTrue(false); end
        function filtreVu(tc)
            tc.onFailure(@noter, IncludingAssumptionFailures=true);
            tc.assumeTrue(false);
        end
    end
end

function noter()
global journalTests
journalTests{end + 1} = 'evalue';
fprintf('texte de la fonction\n');
end
