function lignes = blocs(titre, contenus, largeur)
%BLOCS Les blocs titrés d'un diagnostic de test (interne).
%   LIGNES = matlab.unittest.internal.blocs(TITRE, CONTENUS) écrit, pour
%   chaque cellule de lignes non vide de CONTENUS, TITRE entre deux filets
%   de sa largeur, puis ces lignes, le tout en retrait de 4. LARGEUR donne
%   celle des filets.
%
%   Exemple :
%      l = matlab.unittest.internal.blocs('Titre:', {{'texte'}});
%      l{2}    % '    Titre:'
%
%   Voir aussi MATLAB.UNITTEST.TESTCASE.
    if nargin < 3
        largeur = numel(titre);
    end
    lignes = {};
    filet = repmat('-', 1, largeur);
    for c = contenus
        if ~isempty(c{1})
            lignes = [lignes, {filet, titre, filet}, c{1}]; %#ok<AGROW>
        end
    end
    lignes = matlab.unittest.internal.marge(lignes, 4);
end
