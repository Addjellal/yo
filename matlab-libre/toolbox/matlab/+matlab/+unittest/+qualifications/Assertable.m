classdef (Abstract) Assertable < matlab.unittest.internal.Contenu
%ASSERTABLE Qualifications qui arrêtent le test en cours.
%   Les méthodes assertTrue, assertEqual, assertError... de
%   matlab.unittest.TestCase et de matlab.unittest.fixtures.Fixture
%   viennent de cette classe : un échec arrête le test, qui a échoué et
%   reste incomplet ; les autres tournent. Chacune déclenche l'événement
%   AssertionPassed ou AssertionFailed, dont les données sont un
%   matlab.unittest.qualifications.QualificationEventData.
%
%   Exemple :
%      tc = matlab.unittest.TestCase.forInteractiveUse;
%      tc.assertEqual(1 + 1, 2)            % Assertion passed.
%
%   Voir aussi MATLAB.UNITTEST.TESTCASE, MATLAB.UNITTEST.QUALIFICATIONS.VERIFIABLE.
    events (NotifyAccess = private)
        AssertionPassed
        AssertionFailed
    end
    methods (Sealed)
        function assertTrue(testCase, varargin)
            cadreQualifier(testCase, 'assertTrue', varargin, 0);
        end
        function assertFalse(testCase, varargin)
            cadreQualifier(testCase, 'assertFalse', varargin, 0);
        end
        function assertEqual(testCase, varargin)
            cadreQualifier(testCase, 'assertEqual', varargin, 0);
        end
        function assertNotEqual(testCase, varargin)
            cadreQualifier(testCase, 'assertNotEqual', varargin, 0);
        end
        function assertReturnsTrue(testCase, varargin)
            cadreQualifier(testCase, 'assertReturnsTrue', varargin, 0);
        end
        function assertFail(testCase, varargin)
            cadreQualifier(testCase, 'assertFail', varargin, 0);
        end
        function varargout = assertError(testCase, varargin)
            if nargout == 0
                cadreQualifier(testCase, 'assertError', varargin, 0);
            else
                [varargout{1:nargout}] = cadreQualifier(testCase, 'assertError', ...
                                                          varargin, nargout);
            end
        end
        function varargout = assertWarning(testCase, varargin)
            if nargout == 0
                cadreQualifier(testCase, 'assertWarning', varargin, 0);
            else
                [varargout{1:nargout}] = cadreQualifier(testCase, 'assertWarning', ...
                                                          varargin, nargout);
            end
        end
        function varargout = assertWarningFree(testCase, varargin)
            if nargout == 0
                cadreQualifier(testCase, 'assertWarningFree', varargin, 0);
            else
                [varargout{1:nargout}] = cadreQualifier(testCase, 'assertWarningFree', ...
                                                          varargin, nargout);
            end
        end
        function assertGreaterThan(testCase, varargin)
            cadreQualifier(testCase, 'assertGreaterThan', varargin, 0);
        end
        function assertGreaterThanOrEqual(testCase, varargin)
            cadreQualifier(testCase, 'assertGreaterThanOrEqual', varargin, 0);
        end
        function assertLessThan(testCase, varargin)
            cadreQualifier(testCase, 'assertLessThan', varargin, 0);
        end
        function assertLessThanOrEqual(testCase, varargin)
            cadreQualifier(testCase, 'assertLessThanOrEqual', varargin, 0);
        end
        function assertEmpty(testCase, varargin)
            cadreQualifier(testCase, 'assertEmpty', varargin, 0);
        end
        function assertNotEmpty(testCase, varargin)
            cadreQualifier(testCase, 'assertNotEmpty', varargin, 0);
        end
        function assertSize(testCase, varargin)
            cadreQualifier(testCase, 'assertSize', varargin, 0);
        end
        function assertLength(testCase, varargin)
            cadreQualifier(testCase, 'assertLength', varargin, 0);
        end
        function assertNumElements(testCase, varargin)
            cadreQualifier(testCase, 'assertNumElements', varargin, 0);
        end
        function assertClass(testCase, varargin)
            cadreQualifier(testCase, 'assertClass', varargin, 0);
        end
        function assertInstanceOf(testCase, varargin)
            cadreQualifier(testCase, 'assertInstanceOf', varargin, 0);
        end
        function assertSubstring(testCase, varargin)
            cadreQualifier(testCase, 'assertSubstring', varargin, 0);
        end
        function assertMatches(testCase, varargin)
            cadreQualifier(testCase, 'assertMatches', varargin, 0);
        end
        function assertSameHandle(testCase, varargin)
            cadreQualifier(testCase, 'assertSameHandle', varargin, 0);
        end
        function assertThat(testCase, varargin)
            cadreQualifier(testCase, 'assertThat', varargin, 0);
        end
    end
end
