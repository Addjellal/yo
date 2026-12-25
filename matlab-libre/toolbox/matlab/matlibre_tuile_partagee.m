function t = matlibre_tuile_partagee(axe, m, n)
%MATLIBRE_TUILE_PARTAGEE Partage la tuile d'un axe en plusieurs.
%   T = MATLIBRE_TUILE_PARTAGEE(AXE,M,N) pose une disposition de M rangées
%   et N colonnes dans la tuile de AXE, à côté de lui. Ce qu'on y met suit
%   la tuile : la grille peut changer, la disposition être copiée, exportée
%   ou effacée. NEXTTILE sans argument continue dans la disposition de AXE,
%   non dans T.
%
%   T = [] si AXE n'est pas dans une disposition en tuiles.
%
%   Cette fonction est un utilitaire interne de PLOTMATRIX, STACKEDPLOT et
%   BODE : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      tiledlayout(1, 2);
%      a = nexttile;
%      t = matlibre_tuile_partagee(a, 2, 1);
%      t.GridSize                    % 2 1
%
%   Voir aussi TILEDLAYOUT, NEXTTILE, PLOTMATRIX, STACKEDPLOT.
    t = [];
    if ~isa(axe.Parent, 'matlab.graphics.layout.TiledChartLayout')
        return;
    end
    t = tiledlayout(axe.Parent, m, n, 'TileSpacing', 'tight', 'Padding', 'tight', ...
                    'Tag', 'matlibre_tuile_partagee');
    t.Layout.Tile = axe.Layout.Tile;
    t.Layout.TileSpan = axe.Layout.TileSpan;
end
