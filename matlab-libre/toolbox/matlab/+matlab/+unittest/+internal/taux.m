function texte = taux(compte, detail)
%TAUX Un taux de couverture, prêt à écrire (interne).
%   TEXTE = matlab.unittest.internal.taux([FAIT TOTAL]) est un pourcentage
%   entier, « n/a » si TOTAL est nul ; TAUX([FAIT TOTAL], true) le fait
%   précéder du compte. 100 % ne se dit que si tout a tourné.
%
%   Exemple :
%      matlab.unittest.internal.taux([8 17], true)    % '8/17 (47%)'
%
%   Voir aussi MATLAB.COVERAGE.RESULT.
    if compte(2) == 0
        texte = 'n/a';
    elseif compte(1) < compte(2)
        texte = sprintf('%d%%', min(99, round(100 * compte(1) / compte(2))));
    else
        texte = '100%';
    end
    if nargin > 1 && detail
        texte = sprintf('%d/%d (%s)', compte(1), compte(2), texte);
    end
end
