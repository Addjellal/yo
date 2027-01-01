classdef DOCXTestReportPlugin < matlab.unittest.plugins.TestReportPlugin
%DOCXTESTREPORTPLUGIN Écrit un rapport Word des tests.
%   Le greffon que rend producingDOCX de
%   matlab.unittest.plugins.TestReportPlugin. Ses propriétés se lisent
%   seulement : PageOrientation, 'portrait' ou 'landscape',
%   IncludeCommandWindowText, IncludePassingDiagnostics et LoggingLevel.
%
%   Exemple :
%      p = matlab.unittest.plugins.TestReportPlugin.producingDOCX;
%      p.PageOrientation    % 'portrait'
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.TESTREPORTPLUGIN, MATLAB.UNITTEST.TESTRESULT, TESTRUNNER.
    properties (SetAccess = private)
        PageOrientation = 'portrait'
    end
    methods (Access = protected)
        function regler(plugin, arguments)
            regler@matlab.unittest.plugins.TestReportPlugin(plugin, arguments, ...
                {'PageOrientation', 'portrait', 'Title', 'MATLAB® Test Report'});
            matlab.unittest.internal.exigerExtension(plugin.Options.Destination, '.docx')
            plugin.PageOrientation = ...
                matlab.unittest.internal.orientation(plugin.Options.PageOrientation);
            plugin.Options.PageOrientation = plugin.PageOrientation;
        end
        function rediger(~, varargin)
            matlab.unittest.internal.rapportDOCX(varargin{:});
        end
    end
end
