function a = rosser(classe)
%ROSSER Une matrice symétrique d'essai pour le calcul des valeurs propres.
%   A = ROSSER est une matrice de 8 sur 8, à éléments entiers. Elle a une
%   valeur propre double, 1000, trois autres presque égales, une nulle, une
%   petite et deux opposées : tout ce qui gêne un algorithme.
%   A = ROSSER('single') la rend en simple précision.
%
%   Exemple :
%      round(eig(rosser))'      % [-1020 0 0 1000 1000 1020 1020 1020]
%
%   Voir aussi WILKINSON, HILB, EIG.
    a = [ 611  196 -192  407   -8  -52  -49   29
          196  899  113 -192  -71  -43   -8  -44
         -192  113  899  196   61   49    8   52
          407 -192  196  611    8   44   59  -23
           -8  -71   61    8  411 -599  208  208
          -52  -43   49   44 -599  411  208  208
          -49   -8    8   59  208  208   99 -911
           29  -44   52  -23  208  208 -911   99];
    if nargin > 0, a = cast(a, classe); end
end
