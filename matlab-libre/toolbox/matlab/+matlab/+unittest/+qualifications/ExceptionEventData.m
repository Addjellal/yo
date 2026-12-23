classdef ExceptionEventData < event.EventData
%EXCEPTIONEVENTDATA Données de l'événement ExceptionThrown d'un test.
%   Ce que reçoit un écouteur de ExceptionThrown, que déclenche une erreur
%   qu'un test n'a pas attrapée : Exception est le MException.
%
%   Exemple :
%      d = matlab.unittest.qualifications.ExceptionEventData(MException('a:b', 'non'));
%      d.Exception.identifier    % 'a:b'
%
%   Voir aussi MATLAB.UNITTEST.TESTCASE, ADDLISTENER, MEXCEPTION.
    properties (SetAccess = immutable)
        Exception = []
    end
    methods
        function d = ExceptionEventData(exception)
            if nargin > 0
                d.Exception = exception;
            end
        end
    end
end
