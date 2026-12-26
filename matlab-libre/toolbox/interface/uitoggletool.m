function h = uitoggletool(varargin)
%UITOGGLETOOL Bouton à deux états d'une barre d'outils.
%   H = UITOGGLETOOL(B) ajoute un bouton bascule à la barre d'outils B
%   (UITOOLBAR), à droite des autres. Sans B, il va dans la barre de la
%   figure courante, créée s'il le faut.
%   H = UITOGGLETOOL(...,Nom,Valeur,...) le règle comme UIPUSHTOOL : 'Icon',
%   'CData', 'Tooltip', 'Separator'...
%
%   'State' dit s'il est enfoncé ('on') ou non ('off'). Un clic le change,
%   lance 'OnCallback' ou 'OffCallback', puis 'ClickedCallback'. Changer State
%   par programme lance aussi l'un des deux premiers.
%
%   Exemple :
%      f = uifigure;
%      b = uitoolbar(f);
%      h = uitoggletool(b, 'State', 'on');
%      h.OffCallback = @(src, evt) disp('relevé');
%      h.State = 'off';
%      close(f)
%
%   Voir aussi UITOOLBAR, UIPUSHTOOL, UITOGGLEBUTTON, UISWITCH.
    h = matlibre_uicomposant('uitoggletool', varargin{:});
end
