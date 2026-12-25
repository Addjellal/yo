function h = uipushtool(varargin)
%UIPUSHTOOL Bouton d'une barre d'outils.
%   H = UIPUSHTOOL(B) ajoute un bouton à la barre d'outils B (UITOOLBAR), à
%   droite des autres. Sans B, il va dans la barre de la figure courante,
%   créée s'il le faut.
%   H = UIPUSHTOOL(...,Nom,Valeur,...) le règle :
%
%   'Icon' : un fichier d'image, nommé par son chemin ou trouvé sur le chemin
%   de recherche, ou un tableau M×N×3 en couleurs. Plus grande que 16 pixels
%   de côté, l'image se réduit. 'CData', plus ancien, ne prend qu'un tableau,
%   dont il ne garde que les 16×16 pixels du centre.
%   'ClickedCallback' est lancé par un clic ; 'Tooltip' s'affiche au survol ;
%   'Separator' à 'on' trace un trait à sa gauche.
%
%   Exemple :
%      f = uifigure;
%      b = uitoolbar(f);
%      bleu = cat(3, zeros(16), zeros(16), ones(16));
%      h = uipushtool(b, 'Icon', bleu, 'Tooltip', 'Bleu');
%      h.ClickedCallback = @(src, evt) disp(src.Tooltip);
%      h.Enable                        % 'on'
%      close(f)
%
%   Voir aussi UITOOLBAR, UITOGGLETOOL, UIBUTTON, UIIMAGE.
    h = matlibre_uicomposant('uipushtool', varargin{:});
end
