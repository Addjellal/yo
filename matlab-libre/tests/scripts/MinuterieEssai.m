classdef MinuterieEssai < timer
%MINUTERIEESSAI Une classe dérivée de timer, pour test_minuteries.
%
%   Exemple :
%      m = MinuterieEssai;
%      isa(m, 'timer')                 % 1
%      delete(m)
%
%   Voir aussi TIMER.
    properties
        Suivis = 0
    end
end
