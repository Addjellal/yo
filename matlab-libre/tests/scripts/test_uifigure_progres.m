% test_uifigure_progres.m — « uiprogressdlg », sans bureau : les propriétés de
% la page ProgressDialog, l'annulation, la fermeture.
disp('--- uiprogressdlg ---');
close all force

f = uifigure;
%% --------------------------------------------------- les valeurs par défaut
d = uiprogressdlg(f);
assert(isa(d, 'matlab.ui.dialog.ProgressDialog') && isvalid(d));
assert(isequal(d.Value, 0) && isa(d.Value, 'double'));
assert(strcmp(d.Message, '') && strcmp(d.Title, '') && strcmp(d.Icon, ''));
assert(strcmp(d.Interpreter, 'none') && strcmp(d.CancelText, 'Cancel'));
for nom = {'Indeterminate', 'ShowPercentage', 'Cancelable'}
    assert(strcmp(d.(nom{1}), 'off'));
end
assert(islogical(d.CancelRequested) && ~d.CancelRequested);
assert(isempty(f.Children), 'la boite n''est pas un enfant de la fenetre');
assert(isgraphics(d) && ~isgraphics(d, 'uiprogressdlg'), 'elle n''a pas de Type');
assert(isempty(findobj(f, '-not', 'Type', 'figure')));
findall(f);                         % ne tombe pas sur une propriete absente
close(d)
assert(~isvalid(d) && isvalid(f), 'close ne ferme que la boite');
refuse(@() close(d), 'MATLAB:class:InvalidHandle');
refuse(@() d.Value, 'MATLAB:class:InvalidHandle');

%% ------------------------------------------------- les écrire et les relire
sortie = evalc(['d = uiprogressdlg(f, Title="Calcul", Message="Depart", ' ...
                'Value=0.25, CancelText=''Stop'');']);
assert(contains(sortie, 'Calcul') && contains(sortie, 'Depart'), ...
       'sans bureau, le depart s''ecrit dans la console');
assert(isempty(evalc('d.Message = ''Suite'';')), 'la suite non');
assert(d.Value == 0.25 && strcmp(d.Title, 'Calcul') && strcmp(d.CancelText, 'Stop'));
assert(strcmp(d.Message, 'Suite') && ischar(d.Message));
d.Message = {'Une', 'Deux'};
assert(isequal(d.Message, {'Une', 'Deux'}));
d.Message = ["Une" "Deux"];
assert(isequal(d.Message, ["Une" "Deux"]));
d.Message = sprintf('Une\nDeux');
assert(strcmp(d.Message, sprintf('Une\nDeux')));
d.Message = '';
assert(isempty(d.Message));
d.Value = 1;
d.Value = 0;
set(d, 'Value', 0.5, 'Interpreter', 'html', 'Indeterminate', true);
assert(get(d, 'Value') == 0.5 && strcmp(d.Interpreter, 'html') && ...
       strcmp(d.Indeterminate, 'on'));
d.ShowPercentage = 1;
assert(strcmp(d.ShowPercentage, 'on'));
for nom = {'question', 'info', 'success', 'warning', 'error', ''}
    d.Icon = nom{1};
    assert(strcmp(d.Icon, nom{1}));
end
d.Icon = zeros(4, 4, 3);
d.Icon = eye(4);
assert(isequal(d.Icon, eye(4)), 'une image en gris aussi');

%% ---------------------------------------------------------- ce qui se refuse
refuse(@() set(d, 'Value', 1.01), 'MATLAB:hg:InvalidProperty');
refuse(@() set(d, 'Value', -0.01), 'MATLAB:hg:InvalidProperty');
refuse(@() set(d, 'Value', NaN), 'MATLAB:hg:InvalidProperty');
refuse(@() set(d, 'Value', [0 1]));
refuse(@() set(d, 'Interpreter', 'markdown'), 'MATLAB:hg:InvalidProperty');
refuse(@() set(d, 'Icon', 'introuvable.png'), 'MATLAB:hg:InvalidProperty');
refuse(@() set(d, 'CancelRequested', true), 'MATLAB:hg:propswch:PropertyReadOnly');
refuse(@() set(d, 'Position', [1 1 1 1]), 'MATLAB:hg:InvalidProperty');
assert(d.Value == 0.5, 'une valeur refusee ne change rien');
refuse(@() uiprogressdlg());
refuse(@() uiprogressdlg(1), 'MatLibre:dialog:InvalidFigure');
refuse(@() uiprogressdlg(uibutton(f)), 'MatLibre:dialog:InvalidFigure');
refuse(@() uiprogressdlg(figure('Visible', 'off')), 'MatLibre:dialog:InvalidFigure');
close all
refuse(@() uiprogressdlg(f, 'Parent', f), 'MATLAB:hg:InvalidProperty');
refuse(@() uiprogressdlg(f, 'Value', 2), 'MATLAB:hg:InvalidProperty');

%% --------------------------------------------------------------- l'annulation
matlibre_declencher_controle(d);
assert(~d.CancelRequested, 'sans Cancelable, pas de bouton a presser');
d.Cancelable = 'on';
pas = 0;
for k = 1:10
    if d.CancelRequested, break, end
    pas = k;
    d.Value = k / 10;
    if k == 4, matlibre_declencher_controle(d); end
end
assert(pas == 4 && d.CancelRequested && isvalid(d), 'au programme de fermer la boite');
% Une alerte ouverte en meme temps garde sa reponse.
ferme = false;
evalc('uialert(f, ''a'', ''b'', ''CloseFcn'', @(s, e) assignin(''base'', ''ferme'', true))');
d2 = uiprogressdlg(f);
matlibre_declencher_controle(f);
assert(evalin('base', 'ferme') && isvalid(d2));
delete(d2)
assert(~isvalid(d2));

%% --------------------------------------------------------------- la fermeture
autre = figure('Visible', 'off');
close(d, 'force')
assert(~isvalid(d) && isvalid(autre), 'la figure courante reste');
close(autre)
d = uiprogressdlg(f);
assert(close(d) == 1);
d = uiprogressdlg(f);
close(f)
assert(~isvalid(d), 'elle part avec sa fenetre');
disp('uiprogressdlg : ok');

function refuse(appel, identifiant)
    try
        appel();
    catch err
        if nargin > 1
            assert(strcmp(err.identifier, identifiant), err.identifier);
        end
        return
    end
    error('MatLibre:essai', 'une erreur etait attendue');
end
