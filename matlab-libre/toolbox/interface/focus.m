function focus(c)
%FOCUS Donne le clavier à un composant d'une fenêtre d'application.
%   FOCUS(C) met la fenêtre du composant C devant les autres et lui donne le
%   clavier : un bouton se presse alors par la barre d'espace, un champ se
%   remplit sans qu'on le clique.
%
%   Un conteneur, un UILABEL, un UIGAUGE ne le reçoivent pas : FOCUS lève une
%   erreur. Un composant invisible ou inactif le laisse où il est.
%
%   Exemple :
%      f = uifigure;
%      champ = uieditfield(f);
%      focus(champ)
%      close(f)
%
%   Voir aussi UIFIGURE, UIBUTTON, UITEXTAREA, SCROLL.
    narginchk(1, 1);
    matlibre_focus(c);
end
