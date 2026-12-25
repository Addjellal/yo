% GET et SET sur les objets d'une classe d'utilisateur, comme le disent les
% pages matlab.mixin.SetGet, « get », « set » et « Implement Set/Get Interface
% for Properties ».

%% ------------------------------------------------------------- un objet
h = ReglableEssai(7);
assert(get(h, 'Verbosity') == 7 && get(h, "Marker") == 'o');
set(h, 'Marker', 'x', Verbosity=8);
assert(h.Marker == 'x' && h.Verbosity == 8 && get(h, 'Double') == 16);
set(h, struct('Marker', '*', 'Base', 20));
assert(h.Marker == '*' && h.Base == 20);
% « set accesses the property's set method. »
refuse(@() set(h, 'Marker', '-'), 'Invalid marker');
assert(h.Marker == '*');
% SV = get(H) : les propriétés publiques, dans l'ordre de la classe.
s = get(h);
assert(isequal(fieldnames(s)', {'Verbosity', 'Marker', 'Base', 'Version', 'BaseLine', ...
                                'Units', 'Double'}));
assert(s.Verbosity == 8 && strcmp(s.Units, 'points') && s.Double == 16);
% S = set(H) : celles qui se règlent, chacune sa cellule.
s = set(h);
assert(isfield(s, 'Marker') && ~isfield(s, 'Units') && ~isfield(s, 'Secret'));
assert(iscell(s.Marker) && isempty(s.Marker) && isequal(set(h, 'Marker'), {}));
refuse(@() set(h, 'Units', 'cm'), 'Setting the ''Units'' property');

%% ---------------------------------------------- les noms incomplets
assert(get(h, 'marker') == '*');
% « Ver » : Verbosity, de priorité 1, passe devant Version, de priorité 2.
set(h, 'Ver', 10);
assert(h.Verbosity == 10 && h.Version == 3);
assert(get(h, 'Vers') == 3);
% « A full name match with nonmatching case takes precedence ».
set(h, 'base', 1);
assert(h.Base == 1 && h.BaseLine == 4);
assert(get(h, 'basel') == 4);
refuse(@() get(h, 'Zut'), 'The name ''Zut'' is not an accessible property');
refuse(@() get(h, 'Sec'), 'is not an accessible property');
assert(get(h, 'Secret') == 5);
refuse(@() h.marker, 'marker');
% Le nom exact.
p = ReglableExactEssai;
set(p, 'Number', 8);
assert(get(p, 'Number') == 8);
refuse(@() set(p, 'number', 9), ['The name ''number'' is not an accessible property for an ' ...
                                 'instance of class ''ReglableExactEssai''.']);
refuse(@() get(p, 'Num'), 'not an accessible property');

%% ------------------------------------------------------- un tableau
H = [ReglableEssai(1) ReglableEssai(2) ReglableEssai(3)];
assert(isequal(get(H, 'Verbosity'), {1; 2; 3}), 'une colonne quelle que soit la forme de H');
assert(isequal(get(H, {'Verbosity', 'Marker'}), {1 'o'; 2 'o'; 3 'o'}));
assert(isequal(get(H(2), {'Verbosity', 'Marker'}), {2 'o'}));
s = get(H);
assert(isequal(size(s), [3 1]) && s(3).Verbosity == 3);
set(H, 'Base', 9);
assert(isequal([H.Base], [9 9 9]));
set(H, {'Verbosity', 'Marker'}, {4 'x'; 5 '*'; 6 'o'});
assert(isequal([H.Verbosity], [4 5 6]) && strcmp([H.Marker], 'x*o'));
set(H, {'Base', 'Version'}, {1 2});
assert(isequal([H.Base H.Version], [1 1 1 2 2 2]));
refuse(@() set(H, {'Base', 'Version'}, {1 2; 3 4}), 'one row per object');
refuse(@() affiche(H), 'single object');

%% ---------------------------------------------- l'affichage, et le reste
s = evalc('get(h)');
assert(contains(s, 'Verbosity: 10') && contains(s, 'Units: ''points''') && ...
       ~contains(s, 'Secret'));
s = evalc('set(h)');
assert(contains(s, 'Verbosity: {}') && ~contains(s, 'Units'));
assert(strcmp(strtrim(evalc('get(p)')), 'numero 8'));
assert(strcmp(strtrim(evalc('set(p)')), 'Number se regle'));
% Une classe qui ne dérive que de handle n'a ni GET ni SET : le dire, au
% lieu de ne rien faire.
refuse(@() get(inputParser), 'Undefined function ''get'' for input arguments of type');
refuse(@() set(inputParser, 'FunctionName', 'f'), 'Undefined function ''set''');
delete(h);
refuse(@() get(h, 'Base'), 'Invalid or deleted object');

function affiche(H)
    get(H)
end

function refuse(f, morceau)
    refus = '';
    try
        f();
    catch e
        refus = e.message;
    end
    assert(contains(refus, morceau), 'attendu « %s », obtenu « %s »', morceau, refus);
end
