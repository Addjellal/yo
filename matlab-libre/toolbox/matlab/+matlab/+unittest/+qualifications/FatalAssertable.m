classdef (Abstract) FatalAssertable < matlab.unittest.internal.Contenu
%FATALASSERTABLE Qualifications qui abandonnent toute la session.
%   Les méthodes fatalAssertTrue, fatalAssertEqual... de
%   matlab.unittest.TestCase et de matlab.unittest.fixtures.Fixture
%   viennent de cette classe : un échec arrête le test et ceux qui
%   devaient suivre. Chacune déclenche l'événement FatalAssertionPassed ou
%   FatalAssertionFailed, dont les données sont un
%   matlab.unittest.qualifications.QualificationEventData.
%
%   Exemple :
%      tc = matlab.unittest.TestCase.forInteractiveUse;
%      tc.fatalAssertEqual(1 + 1, 2)       % Fatal assertion passed.
%
%   Voir aussi MATLAB.UNITTEST.TESTCASE, MATLAB.UNITTEST.QUALIFICATIONS.ASSERTABLE.
    events (NotifyAccess = private)
        FatalAssertionPassed
        FatalAssertionFailed
    end
    methods (Sealed)
        function fatalAssertTrue(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertTrue', varargin, 0);
        end
        function fatalAssertFalse(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertFalse', varargin, 0);
        end
        function fatalAssertEqual(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertEqual', varargin, 0);
        end
        function fatalAssertNotEqual(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertNotEqual', varargin, 0);
        end
        function fatalAssertReturnsTrue(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertReturnsTrue', varargin, 0);
        end
        function fatalAssertFail(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertFail', varargin, 0);
        end
        function varargout = fatalAssertError(testCase, varargin)
            if nargout == 0
                cadreQualifier(testCase, 'fatalAssertError', varargin, 0);
            else
                [varargout{1:nargout}] = cadreQualifier(testCase, 'fatalAssertError', ...
                                                          varargin, nargout);
            end
        end
        function varargout = fatalAssertWarning(testCase, varargin)
            if nargout == 0
                cadreQualifier(testCase, 'fatalAssertWarning', varargin, 0);
            else
                [varargout{1:nargout}] = cadreQualifier(testCase, 'fatalAssertWarning', ...
                                                          varargin, nargout);
            end
        end
        function varargout = fatalAssertWarningFree(testCase, varargin)
            if nargout == 0
                cadreQualifier(testCase, 'fatalAssertWarningFree', varargin, 0);
            else
                [varargout{1:nargout}] = cadreQualifier(testCase, 'fatalAssertWarningFree', ...
                                                          varargin, nargout);
            end
        end
        function fatalAssertGreaterThan(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertGreaterThan', varargin, 0);
        end
        function fatalAssertGreaterThanOrEqual(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertGreaterThanOrEqual', varargin, 0);
        end
        function fatalAssertLessThan(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertLessThan', varargin, 0);
        end
        function fatalAssertLessThanOrEqual(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertLessThanOrEqual', varargin, 0);
        end
        function fatalAssertEmpty(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertEmpty', varargin, 0);
        end
        function fatalAssertNotEmpty(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertNotEmpty', varargin, 0);
        end
        function fatalAssertSize(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertSize', varargin, 0);
        end
        function fatalAssertLength(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertLength', varargin, 0);
        end
        function fatalAssertNumElements(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertNumElements', varargin, 0);
        end
        function fatalAssertClass(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertClass', varargin, 0);
        end
        function fatalAssertInstanceOf(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertInstanceOf', varargin, 0);
        end
        function fatalAssertSubstring(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertSubstring', varargin, 0);
        end
        function fatalAssertMatches(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertMatches', varargin, 0);
        end
        function fatalAssertSameHandle(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertSameHandle', varargin, 0);
        end
        function fatalAssertThat(testCase, varargin)
            cadreQualifier(testCase, 'fatalAssertThat', varargin, 0);
        end
    end
end
