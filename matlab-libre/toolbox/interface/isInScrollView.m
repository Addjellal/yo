function tf = isInScrollView(conteneur, comp)
%ISINSCROLLVIEW Dit si un composant se voit dans un conteneur qui défile.
%   TF = ISINSCROLLVIEW(C,COMP) vaut true si une partie au moins du composant
%   COMP se voit dans le conteneur C, à sa taille et à sa place du moment.
%   Pour un vecteur de composants, TF en a la taille.
%
%   Exemple :
%      f = uifigure('Position', [680 558 300 300], 'Scrollable', 'on');
%      s = uispinner(f, 'Position', [400 150 100 22]);
%      isInScrollView(f, s)            % 0
%      scroll(f, 'right')
%      isInScrollView(f, s)            % 1
%      close(f)
%
%   Voir aussi SCROLL, UIFIGURE, UIGRIDLAYOUT, UIPANEL.
    narginchk(2, 2);
    [vue, places] = matlibre_vue_defilement(conteneur, comp);
    tf = places(:, 1) < vue(1) + vue(3) & places(:, 1) + places(:, 3) > vue(1) & ...
         places(:, 2) < vue(2) + vue(4) & places(:, 2) + places(:, 4) > vue(2);
    tf = reshape(tf, size(comp));
end
