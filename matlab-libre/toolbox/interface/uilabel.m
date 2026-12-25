function h = uilabel(varargin)
%UILABEL Texte posé dans une application.
%   H = UILABEL(PARENT) pose un texte dans PARENT (une fenêtre UIFIGURE,
%   un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans parent, UILABEL crée
%   une fenêtre UIFIGURE.
%   H = UILABEL(...,Nom,Valeur,...) le règle : 'Text' (une cellule de
%   textes fait plusieurs lignes), 'HorizontalAlignment' ('left' par
%   défaut), 'VerticalAlignment' ('center' par défaut), 'WordWrap',
%   'FontSize', 'FontWeight', 'FontColor', 'BackgroundColor'...
%
%   Exemple :
%      f = uifigure;
%      t = uilabel(f, 'Text', 'Amplitude', 'Position', [20 20 80 22]);
%      t.FontWeight = 'bold';
%      t.Text                          % 'Amplitude'
%      close(f)
%
%   Voir aussi UIFIGURE, UIEDITFIELD, UIGRIDLAYOUT, UIBUTTON.
    h = matlibre_uicomposant('uilabel', varargin{:});
end
