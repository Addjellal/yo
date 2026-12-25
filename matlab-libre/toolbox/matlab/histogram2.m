function H = histogram2(varargin)
%HISTOGRAM2 Histogramme à deux dimensions.
%   HISTOGRAM2(X,Y) compte les couples (X,Y) par case d'un quadrillage choisi
%   d'office et dresse une barre par case occupée.
%
%   HISTOGRAM2(X,Y,NBINS) impose le nombre de classes, un scalaire ou
%   [NX NY] ; HISTOGRAM2(X,Y,BORDSX,BORDSY), les bords.
%   HISTOGRAM2('XBinEdges',BX,'YBinEdges',BY,'BinCounts',N) trace des
%   effectifs déjà comptés.
%
%   HISTOGRAM2(...,NOM,VALEUR) règle l'objet : 'DisplayStyle' ('bar3' ou
%   'tile', des tuiles à plat dont la couleur dit l'effectif), 'BinWidth',
%   'BinMethod', 'XBinLimits', 'YBinLimits', 'Normalization',
%   'ShowEmptyBins', 'FaceColor' ('auto', 'flat', 'none' ou une couleur),
%   'EdgeColor', 'FaceAlpha'...
%
%   HISTOGRAM2(AXE,...) trace dans l'axe donné, au lieu de l'axe courant.
%
%   H = HISTOGRAM2(...) rend l'objet : H.Values, H.NumBins, H.XBinEdges,
%   H.YBinEdges... Changer ses classes recompte.
%
%   Exemple :
%      x = randn(1, 500);  y = x + 0.5 * randn(1, 500);
%      h = histogram2(x, y, [12 12], 'DisplayStyle', 'tile');
%      sum(h.Values(:))                 % 500
%
%   Voir aussi HISTCOUNTS2, HISTOGRAM, IMAGESC, HEATMAP.
    nombres = 0;
    while nombres < numel(varargin) && ...
          (isnumeric(varargin{nombres + 1}) || islogical(varargin{nombres + 1}))
        nombres = nombres + 1;
    end
    d = varargin(1:nombres);
    paires = varargin(nombres + 1:end);
    if any(nombres == [1 5]) || nombres > 5 || (nombres == 0 && isempty(paires))
        error('MATLAB:histogram2:InvalidArguments', 'Invalid input arguments.');
    end
    if mod(numel(paires), 2) ~= 0
        error('MATLAB:histogram2:ArgNameValueMismatch', ...
              'Arguments must occur in name-value pairs.');
    end
    reglages = {};
    if nombres >= 2
        if ~isequal(size(d{1}), size(d{2}))
            error('MATLAB:histogram2:XYSizeMismatch', 'X and Y must be the same size.');
        end
        reglages = {'Data', [double(d{1}(:)), double(d{2}(:))]};
        if nombres == 3
            reglages = [reglages, {'NumBins', d{3}}];
        elseif nombres == 4
            reglages = [reglages, {'XBinEdges', d{3}, 'YBinEdges', d{4}}];
        end
    end
    H = matlibre_objet('histogram2', '', false, [reglages, paires]);
    if strcmp(H.DisplayStyle, 'bar3') && ~ishold
        view(3);
    end
    if nargout == 0
        clear H;
    end
end
