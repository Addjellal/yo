function trouvees = timerfindall(varargin)
%TIMERFINDALL Retrouve toutes les minuteries, même cachées.
%   T = TIMERFINDALL, et les formes de TIMERFIND : les minuteries dont
%   ObjectVisibility vaut 'off' y sont aussi.
%
%   « delete(timerfindall) » supprime toutes les minuteries.
%
%   Exemple :
%      t = timer('Tag', 'cachee', 'ObjectVisibility', 'off');
%      isempty(timerfind('Tag', 'cachee'))        % 1
%      isequal(timerfindall('Tag', 'cachee'), t)  % 1
%      delete(t)
%
%   Voir aussi TIMERFIND, TIMER.
    trouvees = matlibre_minuteries_trouvees(false, varargin{:});
end
