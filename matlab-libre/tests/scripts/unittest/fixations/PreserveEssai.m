classdef PreserveEssai < matlab.unittest.TestCase
% Le dossier temporaire reste après un échec, pas après une réussite.
    methods (Test)
        function echoue(tc), dossierDe(tc); tc.verifyTrue(false); end
        function passe(tc), dossierDe(tc); tc.verifyTrue(true); end
    end
end

function dossierDe(tc)
global journalTests
f = tc.applyFixture(matlab.unittest.fixtures.TemporaryFolderFixture( ...
    PreservingOnFailure=true, WithSuffix='_essai'));
journalTests{end + 1} = f.Folder;
end
