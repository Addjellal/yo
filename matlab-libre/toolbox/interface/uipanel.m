function h = uipanel(varargin)
%UIPANEL Panneau qui groupe des composants.
%   H = UIPANEL crée un panneau dans la figure courante.
%   H = UIPANEL(PARENT,'Title',TITRE,'Position',P,...) le pose dans
%   PARENT — une figure, un autre panneau ou un UIBUTTONGROUP — et le
%   règle. Dans une figure, Units vaut 'normalized' et Position
%   [0 0 1 1] par défaut : le panneau occupe son parent. Les UICONTROL
%   posés dedans se placent par rapport à lui, et le cacher les cache.
%
%   Dans une fenêtre UIFIGURE, H = UIPANEL(F,...) pose le panneau parmi
%   les composants de l'application ; UIPANEL(F,TITRE,POSITION) est
%   alors une forme courte.
%
%   Exemples :
%      f = figure('Visible', 'off');
%      p = uipanel(f, 'Title', 'Options', 'Position', [0.05 0.05 0.5 0.9]);
%      c = uicontrol(p, 'Style', 'checkbox', 'String', 'Journaliser');
%      isequal(c.Parent, p)            % true
%      close(f)
%
%      f = uifigure;
%      p = uipanel(f, 'Title', 'Options', 'Position', [20 20 200 150]);
%      uicheckbox(p, 'Text', 'Journaliser');
%      numel(p.Children)
%
%   Voir aussi UICONTROL, UIBUTTONGROUP, UIFIGURE, UITABLE, UIAXES.
    if nargin >= 1 && isa(varargin{1}, 'UIComposant')
        h = panneauApplication(varargin{1}, varargin(2:end));
    else
        h = matlibre_uiconteneur('uipanel', varargin{:});
    end
end

function h = panneauApplication(parent, reste)
%PANNEAUAPPLICATION Le panneau d'une fenêtre UIFIGURE.
    id = matlibre_ui_creer('panel', identifiantParent(parent));
    matlibre_ui_poser(id, 'Title', '');
    matlibre_ui_poser(id, 'Position', [10 10 200 150]);
    if matlibre_ui_nomme(reste)
        matlibre_ui_appliquer(id, reste);
    else
        if numel(reste) >= 1 && ~isempty(reste{1})
            matlibre_ui_poser(id, 'Title', reste{1});
        end
        if numel(reste) >= 2 && ~isempty(reste{2})
            matlibre_ui_poser(id, 'Position', reste{2});
        end
    end
    h = UIComposant(id);
end
