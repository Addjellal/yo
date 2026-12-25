function h = uitab(varargin)
%UITAB Onglet d'un groupe.
%   H = UITAB(GROUPE) ajoute un onglet à GROUPE, un UITABGROUP. Sans
%   parent, UITAB crée le groupe dans la figure courante.
%   H = UITAB(...,Nom,Valeur,...) le règle : 'Title', 'BackgroundColor',
%   'ForegroundColor'...
%
%   Les composants posés dans l'onglet ne se voient que quand il est
%   choisi. Sa Position se lit, mais ne s'écrit pas : il occupe son
%   groupe.
%
%   Exemple :
%      f = uifigure;
%      g = uitabgroup(f);
%      t = uitab(g, 'Title', 'Réglages');
%      b = uibutton(t, 'Text', 'Appliquer');
%      isequal(b.Parent, t)            % true
%      close(f)
%
%   Voir aussi UITABGROUP, UIPANEL, UIGRIDLAYOUT, UIFIGURE.
    h = matlibre_uicomposant('uitab', varargin{:});
end
