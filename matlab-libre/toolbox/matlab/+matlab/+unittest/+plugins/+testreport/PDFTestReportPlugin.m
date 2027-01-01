classdef PDFTestReportPlugin < matlab.unittest.plugins.TestReportPlugin
%PDFTESTREPORTPLUGIN Écrit un rapport PDF des tests.
%   Le greffon que rend producingPDF de
%   matlab.unittest.plugins.TestReportPlugin. Ses propriétés se lisent
%   seulement : PageOrientation, 'portrait' ou 'landscape',
%   IncludeCommandWindowText, IncludePassingDiagnostics et LoggingLevel.
%
%   Exemple :
%      p = matlab.unittest.plugins.TestReportPlugin.producingPDF;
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
            matlab.unittest.internal.exigerExtension(plugin.Options.Destination, '.pdf')
            plugin.PageOrientation = ...
                matlab.unittest.internal.orientation(plugin.Options.PageOrientation);
            plugin.Options.PageOrientation = plugin.PageOrientation;
        end
        function rediger(~, varargin)
            matlab.unittest.internal.rapportPDF(varargin{:});
        end
    end
end
