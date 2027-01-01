function lignes = lignesBloc(texte)
%LIGNESBLOC Les lignes d'un texte à chasse fixe d'un rapport (interne).
%   LIGNES = matlab.unittest.internal.lignesBloc(TEXTE) coupe TEXTE en une
%   cellule de lignes, sans celles qui sont vides au début et à la fin ;
%   une tabulation avance à la colonne suivante, de huit en huit.
%
%   Exemple :
%      matlab.unittest.internal.lignesBloc(sprintf('\na\n\nb\n'))    % {'a', '', 'b'}
%
%   Voir aussi MATLAB.UNITTEST.INTERNAL.RAPPORTPDF, MATLAB.UNITTEST.INTERNAL.RAPPORTDOCX.
    texte = strrep(reshape(char(texte), 1, []), char([13 10]), newline);
    lignes = strsplit(texte, newline, 'CollapseDelimiters', false);
    pleines = find(~cellfun(@(l) isempty(strtrim(l)), lignes));
    if isempty(pleines)
        lignes = {''};
        return;
    end
    lignes = lignes(pleines(1):pleines(end));
    for k = find(contains(lignes, char(9)))
        morceaux = strsplit(lignes{k}, char(9), 'CollapseDelimiters', false);
        ligne = morceaux{1};
        for m = 2:numel(morceaux)
            ligne = [ligne, blanks(8 - mod(numel(ligne), 8)), morceaux{m}]; %#ok<AGROW>
        end
        lignes{k} = ligne;
    end
end
