function r = extract(texte, quoi)
%EXTRACT Les parties d'un texte qui répondent à un motif.
%   R = EXTRACT(TEXTE,MOTIF) rend tous les passages que MOTIF décrit. MOTIF
%   est un texte, une liste de textes ou un motif, comme DIGITSPATTERN.
%   Une liste N sur 1 de textes donne N lignes, une colonne par passage ;
%   tous ses éléments doivent alors en avoir autant.
%   R = EXTRACT(TEXTE,POSITION) rend le caractère à cette position.
%   R est une liste de string si TEXTE en est une, une cellule sinon.
%
%   Exemple :
%      extract("12 rue, 75011", digitsPattern)      % ["12"; "75011"]
%
%   Voir aussi PATTERN, EXTRACTBETWEEN, EXTRACTAFTER, REGEXP.
    if isnumeric(quoi)
        c = cellstr(texte);
        if ~isscalar(quoi) && ~isequal(size(quoi), size(c))
            error('MATLAB:string:SizeMismatch', ...
                  'The position must be a scalar or have the size of the text.');
        end
        quoi = quoi .* ones(size(c));
        for k = 1:numel(c)
            if quoi(k) < 1 || quoi(k) ~= fix(quoi(k)) || quoi(k) > numel(c{k})
                error('MATLAB:string:PositionOutOfRange', ...
                      'Numeric position %g is not in the text.', quoi(k));
            end
            c{k} = c{k}(quoi(k));
        end
        if isstring(texte), r = reshape(string(c), size(texte)); else, r = c; end
        return
    end
    r = extract(texte, pattern(quoi));
end
