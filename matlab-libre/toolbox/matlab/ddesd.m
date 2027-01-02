function sol = ddesd(ddefun, retards, passe, tspan, options)
%DDESD Équations différentielles à retards variables.
%   SOL = DDESD(F,RETARDS,PASSE,[T0 TF]) résout y'(t) = F(t,y,Z), où Z(:,j) est
%   y(D(j)) et D = RETARDS(t,y) : RETARDS rend des instants, non des durées,
%   et peut dépendre de la solution. Un instant futur est ramené à t. Un
%   vecteur de RETARDS constants s'emploie comme dans DDE23.
%   PASSE donne y avant T0 : une fonction de t, un vecteur constant, ou la
%   solution d'un calcul précédent, qui se prolonge.
%   SOL = DDESD(...,OPTIONS) prend les réglages de DDESET.
%
%   SOL porte x, les instants ; y, une colonne par instant ; yp, les
%   dérivées ; solver ; et, si OPTIONS.Events en a trouvé, xe, ye et ie.
%   DEVAL(SOL,T) donne la solution à tout instant. Sans sortie, la solution
%   se trace.
%
%   MatLibre emploie le couple d'ordre 2 et 3 de DDE23 et en contrôle
%   l'erreur de chaque pas ; MATLAB contrôle un résidu, d'où des pas
%   différents pour la même tolérance.
%
%   Exemple :
%      sol = ddesd(@(t, y, Z) Z, @(t, y) t / 2, 1, [0 1]);
%      deval(sol, 1)      % 2.2715, à la tolérance près
%
%   Voir aussi DDE23, DDESET, DDEGET, DEVAL.
    narginchk(4, 5);
    if nargin < 5, options = []; end
    resultat = matlibre_dde('ddesd', ddefun, retards, passe, tspan, options);
    if nargout > 0
        sol = resultat;
    else
        plot(resultat.x, resultat.y, '-o');
    end
end
