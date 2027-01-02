function p = maskedPattern(motif, masque)
%MASKEDPATTERN Motif dont l'affichage cache le détail.
%   P = MASKEDPATTERN(MOTIF) cherche la même chose que MOTIF, mais s'affiche
%   sous le nom de la variable. P = MASKEDPATTERN(MOTIF,MASQUE) choisit ce qui
%   s'affiche.
%
%   Exemple :
%      an = maskedPattern(digitsPattern(4), "an");
%      extract("le 3 mai 1968", an)      % "1968"
%
%   Voir aussi NAMEDPATTERN, PATTERN.
    motif = pattern(motif);
    if nargin < 2, masque = inputname(1); end
    if isempty(masque)
        error('MATLAB:pattern:MissingName', 'Specify a mask for the pattern.');
    end
    p = pattern.nomme(motif, char(masque));
end
