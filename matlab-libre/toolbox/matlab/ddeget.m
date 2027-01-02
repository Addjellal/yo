function v = ddeget(options, nom, defaut)
%DDEGET Lit un réglage créé par DDESET.
%   V = DDEGET(OPTIONS,NOM) rend la valeur du réglage NOM, ou [] s'il n'a pas
%   été choisi. Les premières lettres du nom suffisent si elles ne conviennent
%   qu'à un seul.
%   V = DDEGET(OPTIONS,NOM,DEFAUT) rend DEFAUT au lieu de [].
%
%   Exemple :
%      ddeget(ddeset('RelTol', 1e-4), 'AbsTol', 1e-6)      % 1e-6
%
%   Voir aussi DDESET, DDE23, DDESD.
    nom = matlibre_nom_abrege(nom, fieldnames(ddeset('RelTol', [])), 'ddeget');
    v = [];
    if isstruct(options) && isfield(options, nom), v = options.(nom); end
    if isempty(v) && nargin > 2, v = defaut; end
end
