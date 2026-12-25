classdef (Abstract) Assumable < matlab.unittest.internal.Contenu
%ASSUMABLE Qualifications qui filtrent un test.
%   Les méthodes assumeTrue, assumeEqual, assumeFail... de
%   matlab.unittest.TestCase et de matlab.unittest.fixtures.Fixture
%   viennent de cette classe : un échec filtre le test, qui n'a ni réussi
%   ni échoué et reste incomplet. Chacune déclenche l'événement
%   AssumptionPassed ou AssumptionFailed, dont les données sont un
%   matlab.unittest.qualifications.QualificationEventData.
%
%   Exemple :
%      tc = matlab.unittest.TestCase.forInteractiveUse;
%      tc.assumeEqual(1 + 1, 2)            % Assumption passed.
%
%   Voir aussi MATLAB.UNITTEST.TESTCASE, MATLAB.UNITTEST.QUALIFICATIONS.VERIFIABLE.
    events (NotifyAccess = private)
        AssumptionPassed
        AssumptionFailed
    end
    methods (Sealed)
        function assumeTrue(testCase, varargin)
            cadreQualifier(testCase, 'assumeTrue', varargin, 0);
        end
        function assumeFalse(testCase, varargin)
            cadreQualifier(testCase, 'assumeFalse', varargin, 0);
        end
        function assumeEqual(testCase, varargin)
            cadreQualifier(testCase, 'assumeEqual', varargin, 0);
        end
        function assumeNotEqual(testCase, varargin)
            cadreQualifier(testCase, 'assumeNotEqual', varargin, 0);
        end
        function assumeReturnsTrue(testCase, varargin)
            cadreQualifier(testCase, 'assumeReturnsTrue', varargin, 0);
        end
        function assumeFail(testCase, varargin)
            cadreQualifier(testCase, 'assumeFail', varargin, 0);
        end
        function varargout = assumeError(testCase, varargin)
            if nargout == 0
                cadreQualifier(testCase, 'assumeError', varargin, 0);
            else
                [varargout{1:nargout}] = cadreQualifier(testCase, 'assumeError', ...
                                                          varargin, nargout);
            end
        end
        function varargout = assumeWarning(testCase, varargin)
            if nargout == 0
                cadreQualifier(testCase, 'assumeWarning', varargin, 0);
            else
                [varargout{1:nargout}] = cadreQualifier(testCase, 'assumeWarning', ...
                                                          varargin, nargout);
            end
        end
        function varargout = assumeWarningFree(testCase, varargin)
            if nargout == 0
                cadreQualifier(testCase, 'assumeWarningFree', varargin, 0);
            else
                [varargout{1:nargout}] = cadreQualifier(testCase, 'assumeWarningFree', ...
                                                          varargin, nargout);
            end
        end
        function assumeGreaterThan(testCase, varargin)
            cadreQualifier(testCase, 'assumeGreaterThan', varargin, 0);
        end
        function assumeGreaterThanOrEqual(testCase, varargin)
            cadreQualifier(testCase, 'assumeGreaterThanOrEqual', varargin, 0);
        end
        function assumeLessThan(testCase, varargin)
            cadreQualifier(testCase, 'assumeLessThan', varargin, 0);
        end
        function assumeLessThanOrEqual(testCase, varargin)
            cadreQualifier(testCase, 'assumeLessThanOrEqual', varargin, 0);
        end
        function assumeEmpty(testCase, varargin)
            cadreQualifier(testCase, 'assumeEmpty', varargin, 0);
        end
        function assumeNotEmpty(testCase, varargin)
            cadreQualifier(testCase, 'assumeNotEmpty', varargin, 0);
        end
        function assumeSize(testCase, varargin)
            cadreQualifier(testCase, 'assumeSize', varargin, 0);
        end
        function assumeLength(testCase, varargin)
            cadreQualifier(testCase, 'assumeLength', varargin, 0);
        end
        function assumeNumElements(testCase, varargin)
            cadreQualifier(testCase, 'assumeNumElements', varargin, 0);
        end
        function assumeClass(testCase, varargin)
            cadreQualifier(testCase, 'assumeClass', varargin, 0);
        end
        function assumeInstanceOf(testCase, varargin)
            cadreQualifier(testCase, 'assumeInstanceOf', varargin, 0);
        end
        function assumeSubstring(testCase, varargin)
            cadreQualifier(testCase, 'assumeSubstring', varargin, 0);
        end
        function assumeMatches(testCase, varargin)
            cadreQualifier(testCase, 'assumeMatches', varargin, 0);
        end
        function assumeSameHandle(testCase, varargin)
            cadreQualifier(testCase, 'assumeSameHandle', varargin, 0);
        end
        function assumeThat(testCase, varargin)
            cadreQualifier(testCase, 'assumeThat', varargin, 0);
        end
    end
end
