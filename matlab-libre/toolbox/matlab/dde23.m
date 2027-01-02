function sol = dde23(ddefun, retards, passe, tspan, options)
%DDE23 Équations différentielles à retards constants.
%   SOL = DDE23(F,RETARDS,PASSE,[T0 TF]) résout y'(t) = F(t,y,Z), où Z(:,j) est
%   y(t - RETARDS(j)). PASSE donne y avant T0 : une fonction de t, un vecteur
%   constant, ou la solution SOL d'un calcul précédent, qui se prolonge.
%   SOL = DDE23(...,OPTIONS) prend les réglages de DDESET.
%
%   SOL porte x, les instants ; y, une colonne par instant ; yp, les
%   dérivées ; solver ; et, si OPTIONS.Events en a trouvé, xe, ye et ie.
%   DEVAL(SOL,T) donne la solution à tout instant. Sans sortie, la solution
%   se trace.
%
%   La méthode est celle de ODE23, le couple de Bogacki et Shampine d'ordre
%   2 et 3. Les instants où une dérivée saute — le départ et ses reports par
%   les retards — sont des points du calcul ; un pas plus long que le plus
%   petit retard se résout par itération.
%
%   Exemple :
%      sol = dde23(@(t, y, Z) -Z, 1, 1, [0 2]);
%      deval(sol, 1)      % 0, à la tolérance près
%
%   Voir aussi DDESD, DDESET, DDEGET, DEVAL, ODE23.
    narginchk(4, 5);
    if nargin < 5, options = []; end
    resultat = matlibre_dde('dde23', ddefun, retards, passe, tspan, options);
    if nargout > 0
        sol = resultat;
    else
        plot(resultat.x, resultat.y, '-o');
    end
end
