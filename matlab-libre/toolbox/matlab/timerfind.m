function trouvees = timerfind(varargin)
%TIMERFIND Retrouve les minuteries visibles.
%   T = TIMERFIND rend toutes les minuteries en mémoire dont ObjectVisibility
%   vaut 'on', en tableau, ou [] s'il n'y en a pas. Effacer la variable
%   d'une minuterie ne la supprime pas : TIMERFIND la rend.
%   T = TIMERFIND('Nom',VALEUR,...) ne garde que celles dont les propriétés
%   ont ces valeurs ; une VALEUR vide, celles dont la propriété est vide.
%   T = TIMERFIND(S) lit les noms et les valeurs dans une structure.
%   T = TIMERFIND(TABLEAU,'Nom',VALEUR,...) cherche parmi celles-là.
%
%   Exemple :
%      t = timer('Tag', 'essai', 'TimerFcn', 'disp(1)');
%      clear t
%      t = timerfind('Tag', 'essai');
%      t.TimerFcn                      % 'disp(1)'
%      delete(t)
%
%   Voir aussi TIMERFINDALL, TIMER.
    trouvees = matlibre_minuteries_trouvees(true, varargin{:});
end
