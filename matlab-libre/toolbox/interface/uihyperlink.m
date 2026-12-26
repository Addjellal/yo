function h = uihyperlink(varargin)
%UIHYPERLINK Lien vers une page.
%   H = UIHYPERLINK(PARENT) pose un lien dans PARENT (une fenêtre UIFIGURE,
%   un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans parent, UIHYPERLINK crée
%   une fenêtre UIFIGURE.
%   H = UIHYPERLINK(...,Nom,Valeur,...) le règle : 'Text', 'URL',
%   'FontColor', 'VisitedColor' (sa couleur une fois suivi), 'WordWrap',
%   'Position', 'Tooltip' (vide, il montre l'adresse)...
%
%   Un clic ouvre l'adresse 'URL', une page du web ('https://...'), un
%   fichier ('file:///...') ou un courrier ('mailto:...'), puis lance
%   'HyperlinkClickedFcn', dont le second argument porte Source et EventName
%   ('HyperlinkClicked').
%
%   Exemple :
%      f = uifigure;
%      h = uihyperlink(f, 'Text', 'MathWorks');
%      h.URL = 'https://www.mathworks.com/';
%      h.Position                      % [100 100 70 22]
%      close(f)
%
%   Voir aussi UIFIGURE, UIIMAGE, UILABEL, UIBUTTON.
    h = matlibre_uicomposant('uihyperlink', varargin{:});
end
