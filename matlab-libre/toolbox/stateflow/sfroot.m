function racine = sfroot()
%SFROOT La racine des objets de Stateflow.
%   R = SFROOT rend l'objet Simulink.Root, au sommet des modèles de la
%   session : FIND(SFROOT,...) y cherche un diagramme, un état, une
%   donnée.
%
%   Exemple :
%      sfnew racineEssai
%      ch = find(sfroot, '-isa', 'Stateflow.Chart', 'Path', 'racineEssai/Chart');
%      ch.Name                            % 'Chart'
%      close_system('racineEssai', 0);
%
%   Voir aussi SFNEW, STATEFLOW.CHART, SIMULINK.ROOT.
    racine = Simulink.Root();
end
