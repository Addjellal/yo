function A = open(nom, varargin)
%OPEN Ouvre un menu contextuel, un fichier ou une variable.
%   OPEN(CM,X,Y) ouvre le menu contextuel CM au point (X,Y) de sa fenêtre
%   UIFIGURE, en pixels depuis le coin inférieur gauche ; OPEN(CM,[X Y])
%   aussi. Son ContextMenuOpeningFcn ne se lance pas : seul un clic droit le
%   fait. Un point hors de la fenêtre ne montre rien.
%
%   OPEN NOM ouvre un fichier selon son extension : .m dans l'éditeur, .fig
%   dans une fenêtre de figure, .htm ou .html dans le navigateur. Une
%   fonction OPENXXX que vous écrivez reçoit les fichiers .xxx. Sans
%   extension, NOM est une variable, montrée dans l'éditeur de variables, ou
%   un fichier .m.
%   A = OPEN(NOM) rend les variables d'un fichier .mat dans une structure, la
%   poignée de la figure d'un .fig, et [] pour le reste.
%
%   Exemple :
%      x = 3;
%      save('essai_open.mat', 'x');
%      s = open('essai_open.mat');
%      s.x                             % 3
%      delete('essai_open.mat')
%
%   Voir aussi UICONTEXTMENU, EDIT, LOAD, OPENFIG, WHICH.
    if isa(nom, 'matlab.ui.container.ContextMenu')
        narginchk(2, 3);
        if nargin == 2
            lieu = varargin{1};
            if numel(lieu) ~= 2
                error('MatLibre:open:InvalidCoordinates', ...
                      'Coordinates must be a two-element vector [x y].');
            end
            varargin = {lieu(1), lieu(2)};
        end
        matlibre_ouvrir_menu(nom, varargin{:});
        return
    end
    narginchk(1, 1);
    if isstring(nom) && isscalar(nom)
        nom = char(nom);
    end
    if ~ischar(nom)
        error('MatLibre:open:InvalidInput', 'NAME must be a character vector or string scalar.');
    end
    A = [];
    [~, ~, extension] = fileparts(nom);
    if isempty(extension) && evalin('caller', ['exist(''' nom ''', ''var'')']) == 1
        openvar(nom);
        return
    end
    chemin = nom;
    if exist(nom, 'file') ~= 2
        chemin = which(nom);
        if isempty(chemin)
            error('MATLAB:open:fileNotFound', 'File ''%s'' not found.', nom);
        end
    end
    [~, ~, extension] = fileparts(chemin);
    extension = lower(extension);
    outil = ['open' extension(2:end)];
    if ~isempty(which(outil)) && ~strcmp(extension, '.fig')
        if nargout > 0
            A = feval(outil, chemin);
        else
            feval(outil, chemin);
        end
        return
    end
    switch extension
        case '.m'
            edit(chemin);
        case '.mat'
            A = load(chemin);
        case '.fig'
            A = openfig(chemin);
        case {'.htm', '.html'}
            web(chemin);
        otherwise
            error('MatLibre:open:UnsupportedFile', ...
                  'There is no application to open files of type ''%s''.', extension);
    end
end
