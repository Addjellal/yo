function p = namedPattern(motif, nom, description)
%NAMEDPATTERN Motif désigné par un nom à l'affichage.
%   P = NAMEDPATTERN(MOTIF) cherche la même chose que MOTIF, mais s'affiche
%   sous le nom de la variable ; un grand motif qui l'emploie se lit alors
%   mieux, et le détail suit en dessous.
%   P = NAMEDPATTERN(MOTIF,NOM) choisit ce nom, et (MOTIF,NOM,DESCRIPTION) ce
%   que le détail dit.
%
%   Exemple :
%      an = namedPattern(digitsPattern(4), "an");
%      extract("le 3 mai 1968", an)      % "1968"
%
%   Voir aussi MASKEDPATTERN, PATTERN.
    motif = pattern(motif);
    if nargin < 2, nom = inputname(1); end
    if isempty(nom)
        error('MATLAB:pattern:MissingName', 'Specify a name for the pattern.');
    end
    if nargin < 3, description = motif.Ecriture; end
    p = pattern.nomme(motif, char(nom), char(description));
end
