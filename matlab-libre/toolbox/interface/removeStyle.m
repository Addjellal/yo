function removeStyle(comp, rangs)
%REMOVESTYLE Retire les styles d'un composant.
%   REMOVESTYLE(COMP) retire tous les styles qu'ADDSTYLE a posés sur COMP.
%   REMOVESTYLE(COMP,N) retire le style de rang N, ou ceux du vecteur N, dans
%   l'ordre de COMP.StyleConfigurations. Les suivants remontent d'autant.
%
%   Exemple :
%      f = uifigure;
%      t = uitable(f, 'Data', magic(4));
%      addStyle(t, uistyle('FontColor', 'red'), 'column', 1)
%      addStyle(t, uistyle('FontColor', 'blue'), 'column', 2)
%      removeStyle(t, 1)
%      height(t.StyleConfigurations)   % 1
%      close(f)
%
%   Voir aussi ADDSTYLE, UISTYLE.
    narginchk(1, 2);
    [~, poses] = matlibre_styles(comp);
    n = size(poses, 1);
    if nargin < 2
        rangs = 1:n;
    elseif ~isnumeric(rangs) || ~(isempty(rangs) || isvector(rangs)) || ...
            ~all(ismember(rangs, 1:n))
        error('MatLibre:style:InvalidOrder', ...
              'The style order number must be a positive integer no greater than %d.', n);
    end
    poses(rangs, :) = [];
    matlibre_styles(comp, poses);
end
