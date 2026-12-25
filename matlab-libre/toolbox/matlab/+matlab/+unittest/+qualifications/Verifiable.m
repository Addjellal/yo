classdef (Abstract) Verifiable < matlab.unittest.internal.Contenu
%VERIFIABLE Qualifications qui notent l'échec sans arrêter le test.
%   Les méthodes verifyTrue, verifyEqual, verifyError... de
%   matlab.unittest.TestCase viennent de cette classe : un échec est noté,
%   et le test continue. Chacune déclenche l'événement VerificationPassed
%   ou VerificationFailed, dont les données sont un
%   matlab.unittest.qualifications.QualificationEventData.
%
%   Exemple :
%      tc = matlab.unittest.TestCase.forInteractiveUse;
%      tc.verifyEqual(1 + 1, 2)            % Verification passed.
%
%   Voir aussi MATLAB.UNITTEST.TESTCASE, MATLAB.UNITTEST.QUALIFICATIONS.ASSERTABLE.
    events (NotifyAccess = private)
        VerificationPassed
        VerificationFailed
    end
    methods (Sealed)
        function verifyTrue(testCase, varargin)
            cadreQualifier(testCase, 'verifyTrue', varargin, 0);
        end
        function verifyFalse(testCase, varargin)
            cadreQualifier(testCase, 'verifyFalse', varargin, 0);
        end
        function verifyEqual(testCase, varargin)
            cadreQualifier(testCase, 'verifyEqual', varargin, 0);
        end
        function verifyNotEqual(testCase, varargin)
            cadreQualifier(testCase, 'verifyNotEqual', varargin, 0);
        end
        function verifyReturnsTrue(testCase, varargin)
            cadreQualifier(testCase, 'verifyReturnsTrue', varargin, 0);
        end
        function verifyFail(testCase, varargin)
            cadreQualifier(testCase, 'verifyFail', varargin, 0);
        end
        function varargout = verifyError(testCase, varargin)
            if nargout == 0
                cadreQualifier(testCase, 'verifyError', varargin, 0);
            else
                [varargout{1:nargout}] = cadreQualifier(testCase, 'verifyError', ...
                                                          varargin, nargout);
            end
        end
        function varargout = verifyWarning(testCase, varargin)
            if nargout == 0
                cadreQualifier(testCase, 'verifyWarning', varargin, 0);
            else
                [varargout{1:nargout}] = cadreQualifier(testCase, 'verifyWarning', ...
                                                          varargin, nargout);
            end
        end
        function varargout = verifyWarningFree(testCase, varargin)
            if nargout == 0
                cadreQualifier(testCase, 'verifyWarningFree', varargin, 0);
            else
                [varargout{1:nargout}] = cadreQualifier(testCase, 'verifyWarningFree', ...
                                                          varargin, nargout);
            end
        end
        function verifyGreaterThan(testCase, varargin)
            cadreQualifier(testCase, 'verifyGreaterThan', varargin, 0);
        end
        function verifyGreaterThanOrEqual(testCase, varargin)
            cadreQualifier(testCase, 'verifyGreaterThanOrEqual', varargin, 0);
        end
        function verifyLessThan(testCase, varargin)
            cadreQualifier(testCase, 'verifyLessThan', varargin, 0);
        end
        function verifyLessThanOrEqual(testCase, varargin)
            cadreQualifier(testCase, 'verifyLessThanOrEqual', varargin, 0);
        end
        function verifyEmpty(testCase, varargin)
            cadreQualifier(testCase, 'verifyEmpty', varargin, 0);
        end
        function verifyNotEmpty(testCase, varargin)
            cadreQualifier(testCase, 'verifyNotEmpty', varargin, 0);
        end
        function verifySize(testCase, varargin)
            cadreQualifier(testCase, 'verifySize', varargin, 0);
        end
        function verifyLength(testCase, varargin)
            cadreQualifier(testCase, 'verifyLength', varargin, 0);
        end
        function verifyNumElements(testCase, varargin)
            cadreQualifier(testCase, 'verifyNumElements', varargin, 0);
        end
        function verifyClass(testCase, varargin)
            cadreQualifier(testCase, 'verifyClass', varargin, 0);
        end
        function verifyInstanceOf(testCase, varargin)
            cadreQualifier(testCase, 'verifyInstanceOf', varargin, 0);
        end
        function verifySubstring(testCase, varargin)
            cadreQualifier(testCase, 'verifySubstring', varargin, 0);
        end
        function verifyMatches(testCase, varargin)
            cadreQualifier(testCase, 'verifyMatches', varargin, 0);
        end
        function verifySameHandle(testCase, varargin)
            cadreQualifier(testCase, 'verifySameHandle', varargin, 0);
        end
        function verifyThat(testCase, varargin)
            cadreQualifier(testCase, 'verifyThat', varargin, 0);
        end
    end
end
