classdef Root < handle
%SIMULINK.ROOT La racine des modèles de la session et de leurs diagrammes.
%   R = SFROOT rend cet objet. O = FIND(R,CRITERES...) cherche dans tous les
%   modèles chargés, leurs blocs, leurs diagrammes Stateflow et ce qu'ils
%   contiennent ; les critères sont ceux de FIND sur un STATEFLOW.CHART.
%   Une recherche qui retient à la fois des blocs et des objets de
%   Stateflow rend une cellule, sinon une colonne d'objets, [] s'il n'y en a
%   pas.
%
%   Exemple :
%      sfnew racine2
%      a = find(sfroot, 'Name', 'Chart', '-and', '-isa', 'Simulink.Block');
%      a(1).getFullName()                 % 'racine2/Chart'
%      close_system('racine2', 0);
%
%   Voir aussi SFROOT, STATEFLOW.CHART, FIND_SYSTEM.
    methods
        function trouves = find(~, varargin)
            trouves = matlibre_sf_api('trouver', [], varargin);
        end
    end
end
