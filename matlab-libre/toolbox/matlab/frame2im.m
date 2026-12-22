function [x, map] = frame2im(F, varargin)
%FRAME2IM L'image d'une vue.
%   RGB = FRAME2IM(F) rend l'image de F, une vue de GETFRAME ou
%   d'IM2FRAME, en couleurs vraies. Si F porte une palette,
%   [X,MAP] = FRAME2IM(F) rend les indices et la palette.
%
%   Exemple :
%      f = im2frame(uint8([0 1; 1 0]), [0 0 0; 1 0 0]);
%      [x, map] = frame2im(f);
%      x                               % 0 1 ; 1 0
%
%   Voir aussi IM2FRAME, GETFRAME, MOVIE.
    if nargin < 1
        error('MATLAB:minrhs', 'Not enough input arguments.');
    end
    if ~(isstruct(F) && isscalar(F) && all(isfield(F, {'cdata', 'colormap'})))
        error('MATLAB:frame2im:invalidFrame', ...
              'F must be one movie frame: a structure with the fields cdata and colormap.');
    end
    x = F.cdata;
    map = F.colormap;
end
