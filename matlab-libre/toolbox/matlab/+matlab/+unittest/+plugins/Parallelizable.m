classdef (Abstract) Parallelizable < handle
%PARALLELIZABLE Ce qu'hérite un greffon qui marche en parallèle.
%   Un greffon que runInParallel de matlab.unittest.TestRunner accepte
%   dérive à la fois de matlab.unittest.plugins.TestRunnerPlugin et de
%   cette classe. runSession et reportFinalizedSuite tournent alors chez
%   l'appelant, le second une fois par groupe de tests ; runTestSuite et
%   les étapes qu'il contient, sur l'ouvrier du groupe, qui a sa copie du
%   greffon : ce qu'elle y range est perdu, sauf ce qu'elle confie à un
%   tampon, la propriété CommunicationBuffer de ce que l'étape reçoit :
%
%      storeIn(PLUGIN, TAMPON, DONNEES), dans runTestSuite, y met DONNEES ;
%      un second appel les remplace.
%      DONNEES = retrieveFrom(PLUGIN, TAMPON), dans reportFinalizedSuite,
%      les reprend ; retrieveFrom(..., DefaultData=D) rend D si le groupe
%      n'a rien mis, ce qui est sinon une erreur.
%
%   supportsParallel(PLUGIN) dit si le greffon, tel qu'il est réglé, peut
%   tourner en parallèle : vrai, à moins que la sous-classe ne le surcharge.
%
%   Exemple :
%      p = matlab.unittest.plugins.DiagnosticsRecordingPlugin;
%      supportsParallel(p)    % 1
%
%   Voir aussi MATLAB.UNITTEST.TESTRUNNER, MATLAB.UNITTEST.PLUGINS.TESTRUNNERPLUGIN.
    methods
        function oui = supportsParallel(plugin) %#ok<MANU>
            oui = true;
        end
    end
    methods (Sealed)
        function storeIn(plugin, communicationBuffer, data)
            cadreRanger(communicationBuffer, plugin, data);
        end
        function data = retrieveFrom(plugin, communicationBuffer, varargin)
            o = matlab.unittest.internal.optionsNommees(varargin, {'DefaultData', []});
            [trouve, data] = cadreReprendre(communicationBuffer, plugin);
            if trouve
                return;
            end
            if isempty(varargin)
                error('MatLibre:unittest:tamponVide', ...
                      'The plugin stored no data for this group of tests.');
            end
            data = o.DefaultData;
        end
    end
end
