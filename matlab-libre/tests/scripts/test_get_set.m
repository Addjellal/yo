% GET et SET sans valeur, comme le disent leurs pages : get(h) rend toutes
% les propriétés, get(h,{...}) une cellule m sur n, set(h) les propriétés
% qui se règlent et leurs valeurs possibles, set(h,nom) celles d'une seule.
warning('off', 'all');

% --- Les formes de get ---------------------------------------------------
figure; h = plot(1:5); t = text(2, 3, 'mot', 'Tag', 'deux'); h.Tag = 'un';
s = get(h);
assert(isstruct(s) && isscalar(s));
assert(isequal(s.YData, 1:5) && strcmp(s.Type, 'line') && s.LineWidth == h.LineWidth);
assert(isequal(fieldnames(s), sort(fieldnames(s))));
dit = evalc('get(h)');
assert(~isempty(strfind(dit, 'LineWidth')) && ~isempty(strfind(dit, 'YData')));
c = get(h, {'Tag', 'Type'});
assert(isequal(c, {'un', 'line'}));
c = get([h; t], {'Tag', 'Type'});
assert(isequal(c, {'un', 'line'; 'deux', 'text'}));
assert(isequal(get([h; t], 'Tag'), {'un'; 'deux'}));
s = get([h; t]);
assert(numel(s) == 2 && strcmp(s(2).String, 'mot') && isempty(s(1).String));
refus = false;
try, get([h; t]); catch, refus = true; end
assert(refus);                    % sans sortie, un seul objet
assert(isempty(get(gobjects(0))));

% --- Les formes de set ---------------------------------------------------
set([h; t], {'Tag'}, {'a'; 'b'});
assert(isequal(get([h; t], 'Tag'), {'a'; 'b'}));
set(h, struct('LineWidth', 3, 'Color', [0 1 0]));
assert(h.LineWidth == 3 && isequal(h.Color, [0 1 0]));
set([h; t], {'Tag', 'Visible'}, {'c', 'on'; 'd', 'off'});
assert(isequal(get([h; t], {'Tag', 'Visible'}), {'c', 'on'; 'd', 'off'}));
v = set(h, 'LineStyle');
assert(iscell(v) && size(v, 2) == 1 && any(strcmp(v, '--')) && any(strcmp(v, 'none')));
v = set(h, 'LineWidth');
assert(iscell(v) && isempty(v));  % « returns an empty cell array »
v = set(gcf, 'Pointer');
assert(numel(v) == 17 || isempty(v));
s = set(h);
assert(isfield(s, 'LineStyle') && ~isfield(s, 'Type') && ~isfield(s, 'BeingDeleted'));
assert(isequal(s.LineStyle, set(h, 'LineStyle')));

% --- L'épreuve : sur chaque sorte d'objet, chaque propriété que set(h)
% annonce accepte sa propre valeur et chacune de ses valeurs possibles, et
% se relit ; les autres se refusent.
fabriques = {
    @() plot(1:3, [2 5 1]); @() plot3(1:3, 1:3, [2 5 1]); @() bar([3 5 2])
    @() scatter(1:3, 1:3); @() histogram([1 2 2 3 3 3])
    @() histogram2([1 2 2 3], [1 1 2 3]); @() stairs([1 3 2]); @() stem([1 3 2])
    @() area([1 3 2]); @() errorbar([1 3 2], [.1 .2 .1]); @() surf(peaks(5))
    @() imagesc(magic(4)); @() patch([0 1 1], [0 0 1], 'r'); @() text(0.5, 0.5, 'mot')
    @() rectangle('Position', [0 0 1 1]); @() light; @() animatedline(1:3, 1:3)
    @() xline(0.5, '-', 'ici'); @() xregion(0.2, 0.4); @() fplot(@sin, [0 1])
    @() fplot3(@sin, @cos, @(t) t, [0 1]); @() fsurf(@(x, y) x + y, [0 1 0 1])
    @() fimplicit(@(x, y) x - y, [0 1 0 1]); @() fcontour(@(x, y) x + y, [0 1 0 1])
    @() quiver(1:3, 1:3, 1:3, 1:3); @() contourDe(); @() title('t'); @() xlabel('t')
    @() gca; @() gcf; @() legendeDe(); @() colorbar; @() groot};
fautes = {};
for k = 1:numel(fabriques)
    close all; figure; h = fabriques{k}();
    champs = fieldnames(get(h)); possibles = set(h);
    reglables = fieldnames(possibles);
    assert(~any(strcmp(reglables, 'Type')));
    assert(isempty(setdiff(reglables, champs)));
    type = get(h, 'Type');
    for j = 1:numel(reglables)
        nom = reglables{j};
        close all; figure; h = fabriques{k}();
        avant = get(h, nom);
        try
            set(h, nom, avant);
            if ~isequal(get(h, nom), avant), fautes{end + 1} = [type '.' nom]; end
            for q = 1:numel(possibles.(nom))
                valeur = possibles.(nom){q};
                set(h, nom, valeur);
                % Une couleur nommée ou un marqueur se relit sous sa forme.
                relu = get(h, nom);
                if ischar(relu) && ~strcmp(relu, valeur)
                    fautes{end + 1} = [type '.' nom ' = ' valeur];
                end
            end
        catch err
            fautes{end + 1} = [type '.' nom ' : ' err.message];
        end
    end
    % Une propriété en lecture seule refuse même sa propre valeur.
    seules = setdiff(champs, reglables);
    for j = 1:numel(seules)
        refus = false;
        try, set(h, seules{j}, get(h, seules{j})); catch, refus = true; end
        if ~refus, fautes{end + 1} = [type '.' seules{j} ' se laisse ecrire']; end
    end
end
assert(isempty(fautes), strjoin(fautes, sprintf('\n')));

% --- Parent et Children ---------------------------------------------------
% L'ordre des enfants est celui de l'empilement, le dernier tracé en tête.
close all; figure; a = plot(1:3); hold on; b = plot(3:-1:1); t = text(1, 1, 'm');
assert(isequal(get(gca, 'Children'), [t; b; a]));
set(gca, 'Children', [a; t; b]);
assert(isequal(get(gca, 'Children'), [a; t; b]));
svg = matlibre_svg();
refus = '';
try, set(gca, 'Children', [a; b]); catch err, refus = err.message; end
assert(~isempty(strfind(refus, 'permutation')));
refus = false;
try, a.Parent = gcf; catch, refus = true; end
assert(refus);

% --- Color d'un axe : le fond de sa boîte -----------------------------------
set(gca, 'Color', [1 0 0]);
assert(isequal(get(gca, 'Color'), [1 0 0]));
assert(~isempty(strfind(matlibre_svg(), '#FF0000')));
set(gca, 'Color', 'none');
assert(strcmp(get(gca, 'Color'), 'none'));

% --- Faces et Vertices d'un patch s'ecrivent, dans n'importe quel ordre --------
V = [0 0; 1 0; 1 1; 0 1]; F = [1 2 3; 1 3 4];
for ordre = 1:2
    p = patch([0 1 1], [0 0 1], 'r');
    if ordre == 1, set(p, 'Faces', F, 'Vertices', V); else, set(p, 'Vertices', V, 'Faces', F); end
    assert(isequal(p.Faces, F) && isequal(p.Vertices, V));
    assert(isequaln(p.XData(:)', [0 1 1 NaN 0 1 0]) || isequal(p.XData, [0 0; 1 1; 1 0]));
end
p.Vertices = 2 * V;
assert(isequal(p.Faces, F) && isequal(p.Vertices, 2 * V) && max(p.YData(:)) == 2);
p.Faces = [1 2 3 4];
assert(isequal(p.Faces, 1:4) && isequal(p.Vertices, 2 * V));
p = patch('Faces', F, 'Vertices', V, 'FaceVertexCData', [1; 2; 3; 4], 'FaceColor', 'interp');
p.Faces = [1 2 3; 1 3 4; 2 3 4];
assert(size(p.Faces, 1) == 3 && ~isempty(matlibre_svg()));
refusEcrit(p, 'Vertices', ones(3, 5));
refusEcrit(p, 'Faces', [0 1 2]);
refuse(histogram2(randn(20, 1), randn(20, 1)), 'Faces');

% --- Ce que la page d'un objet n'a pas se refuse -----------------------------
refuse(xline(1), 'Clipping');
refuse(text(1, 1, 'x'), 'DisplayName');
refuse(text(1, 1, 'x'), 'Marker');
close all
disp('get et set : ok');

function refuse(h, nom)
    refus = false;
    try, get(h, nom); catch, refus = true; end
    assert(refus, nom);
end

function refusEcrit(h, nom, valeur)
    refus = false;
    try, set(h, nom, valeur); catch, refus = true; end
    assert(refus, nom);
end

function h = contourDe()
    [~, h] = contour(peaks(8));
end

function h = legendeDe()
    plot(1:3);
    h = legend('a');
end
