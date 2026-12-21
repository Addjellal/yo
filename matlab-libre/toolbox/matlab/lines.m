function c = lines(m)
%LINES Palette des couleurs que prennent les courbes.
%   C = LINES(M) rend M lignes [r v b] : les couleurs de l'ordre par défaut
%   des axes, reprises du début quand M en demande plus.
%   C = LINES en rend autant que la palette de la figure courante, 256 sans
%   figure.
%
%   Exemple :
%      c = lines(3)                    % bleu, orange, jaune
%      size(lines(10))                 % 10  3
%      isequal(lines(9), [lines(7); lines(2)])       % 1
%
%   Voir aussi COLORORDER, COLORMAP, PLOT.
    if nargin < 1 || isempty(m)
        f = get(groot, 'CurrentFigure');
        if isempty(f)
            m = 256;
        else
            m = size(colormap(f), 1);
        end
    end
    ordre = [0 0.4470 0.7410; 0.8500 0.3250 0.0980; 0.9290 0.6940 0.1250; ...
             0.4940 0.1840 0.5560; 0.4660 0.6740 0.1880; 0.3010 0.7450 0.9330; ...
             0.6350 0.0780 0.1840];
    c = ordre(mod(0:m - 1, size(ordre, 1)) + 1, :);
end
