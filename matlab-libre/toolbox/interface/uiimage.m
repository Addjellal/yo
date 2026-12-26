function h = uiimage(varargin)
%UIIMAGE Image, à montrer ou à cliquer.
%   H = UIIMAGE(PARENT) pose une image dans PARENT (une fenêtre UIFIGURE, un
%   UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans parent, UIIMAGE crée une
%   fenêtre UIFIGURE.
%   H = UIIMAGE(...,Nom,Valeur,...) la règle :
%
%   'ImageSource' : un fichier (PNG, JPEG, GIF, animé ou non), nommé par son
%   chemin ou trouvé sur le chemin de recherche ; ou un tableau M×N×3 en
%   couleurs ou M×N en gris, de réels entre 0 et 1 ou d'entiers uint8.
%   'ScaleMethod' dit comment elle remplit sa place :
%      'fit'       agrandie ou réduite, en entier, sans la déformer
%      'fill'      agrandie ou réduite pour tout couvrir, et coupée
%      'none'      à sa taille, coupée si elle dépasse
%      'scaledown' comme 'fit' si elle est trop grande, sinon à sa taille
%      'scaleup'   comme 'fit' si elle est plus petite, sinon à sa taille
%      'stretch'   étirée sur toute la place
%   'HorizontalAlignment' et 'VerticalAlignment' la rangent d'un côté ;
%   'BackgroundColor' colore ce qu'elle laisse libre ; 'AltText' la décrit
%   aux lecteurs d'écran.
%
%   Un clic ouvre l'adresse 'URL', puis lance 'ImageClickedFcn', dont le
%   second argument porte Source et EventName ('ImageClicked').
%
%   Exemple :
%      f = uifigure;
%      damier = kron([0 1; 1 0], ones(20));
%      h = uiimage(f, 'ImageSource', damier, 'ScaleMethod', 'stretch');
%      h.ImageClickedFcn = @(src, evt) disp(evt.EventName);
%      h.Position                      % [100 100 100 100]
%      close(f)
%
%   Voir aussi UIFIGURE, UIHYPERLINK, UIBUTTON, UIGRIDLAYOUT, IMSHOW.
    h = matlibre_uicomposant('uiimage', varargin{:});
end
