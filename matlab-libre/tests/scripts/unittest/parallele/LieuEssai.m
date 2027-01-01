classdef LieuEssai < matlab.unittest.TestCase
% Des tests qui changent de dossier et de variables partagees : lances cote a
% cote, ils ne doivent rien voir les uns des autres.
    properties (TestParameter)
        rang = num2cell(1:16)
        objet = struct('poignee', CompteurPartage)
        carte = struct('carte', containers.Map('a', 1))
    end
    properties
        Ici
    end
    methods (TestClassSetup)
        function noter(testCase)
            testCase.Ici = fileparts(mfilename('fullpath'));
        end
    end
    methods (Test)
        function dossier(testCase, rang)
            testCase.verifyEqual(sansLiens(pwd), sansLiens(testCase.Ici));
            for k = 1:5
                cd('autre')
                pause(0.0005 * mod(rang, 3))
                testCase.verifyEqual(sansLiens(pwd), ...
                                     sansLiens(fullfile(testCase.Ici, 'autre')));
                testCase.verifyTrue(isfile('AutreLieuEssai.m'));
                cd('..')
                testCase.verifyTrue(isfile('LieuEssai.m'));
            end
        end
        function poignees(testCase, objet, rang)
            avant = objet.N;
            for k = 1:200
                objet.N = objet.N + 1;
            end
            testCase.verifyEqual(objet.N, avant + 200, sprintf('test %d', rang));
        end
        function cartes(testCase, carte)
            carte('b') = 2;
            testCase.verifyEqual(carte.keys, {'a', 'b'});
        end
        function boucles(testCase)
            % Un pool dans un ouvrier : la boucle y tourne sur place.
            v = zeros(1, 20);
            parfor k = 1:20
                v(k) = k^2;
            end
            testCase.verifyEqual(v, (1:20).^2);
            f = parfeval(@plus, 1, 1, 2);
            testCase.verifyEqual(fetchOutputs(f), 3);
        end
    end
end

function d = sansLiens(d)
% Le dossier sans ses liens : sous macOS, le dossier temporaire en est un.
    contenu = dir(d);
    d = contenu(1).folder;
end
