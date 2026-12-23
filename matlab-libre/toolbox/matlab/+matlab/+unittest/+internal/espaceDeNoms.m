function [racine, prefixe] = espaceDeNoms(dossier)
%ESPACEDENOMS Dossier de base et préfixe d'un dossier d'espace de noms.
%   [RACINE, PREFIXE] = matlab.unittest.internal.espaceDeNoms(DOSSIER) :
%   pour un dossier d'espace de noms (« t/+p/+q »), PREFIXE est « p.q. »,
%   ce qui précède le nom de ses classes, et RACINE le dossier au-dessus du
%   premier « + », « t », qui va sur le chemin (« For test files defined in
%   namespaces, the base folder is the parent of the top-level namespace
%   folder »). Un dossier « @Classe » se traite de même.
%
%   Exemple :
%      [racine, prefixe] = matlab.unittest.internal.espaceDeNoms('/t/+p/+q');
%      prefixe    % 'p.q.'
%
%   Voir aussi MATLAB.UNITTEST.TESTSUITE, FUNCTIONTESTS.
    racine = dossier;
    prefixe = '';
    [parent, feuille] = fileparts(racine);
    while ~isempty(feuille) && any(feuille(1) == '+@')
        if feuille(1) == '+'
            prefixe = [feuille(2:end) '.' prefixe]; %#ok<AGROW>
        end
        racine = parent;
        [parent, feuille] = fileparts(racine);
    end
end
