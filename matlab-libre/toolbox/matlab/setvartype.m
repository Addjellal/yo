function opts = setvartype(opts, varargin)
%SETVARTYPE Change le type de variables dans des options d'import.
%   OPTS = SETVARTYPE(OPTS,TYPE) donne le même type à toutes les variables.
%   OPTS = SETVARTYPE(OPTS,VARIABLES,TYPE) le donne à celles que VARIABLES
%   désigne, par leurs noms ou leurs rangs ; TYPE peut alors être une cellule
%   d'un type par variable.
%
%   Les types : 'double', 'single', les entiers, 'char', 'string',
%   'logical', 'datetime', 'duration', 'categorical'.
%
%   Exemple :
%      f = [tempname '.csv'];
%      writecell({'x', 'y'; 1, 2}, f);
%      opts = setvartype(detectImportOptions(f), 'x', 'int8');
%      t = readtable(f, opts);
%      class(t.x)           % 'int8'
%      delete(f);
%
%   Voir aussi DETECTIMPORTOPTIONS, SETVAROPTS, GETVAROPTS, READTABLE.
    exigerOptions(opts);
    if nargin == 2
        rangs = 1:numel(opts.VariableNames);
        types = varargin{1};
    elseif nargin == 3
        rangs = opts.rangs(varargin{1});
        types = varargin{2};
    else
        error('MATLAB:minrhs', 'Not enough input arguments.');
    end
    types = cellstr(types);
    if isscalar(types), types = repmat(types, 1, numel(rangs)); end
    if numel(types) ~= numel(rangs)
        error('MATLAB:textio:io:NumVariables', ...
              'Specify one type, or one type per selected variable.');
    end
    for k = 1:numel(rangs)
        opts = poserType(opts, rangs(k), types{k});
    end
end

function exigerOptions(opts)
    if ~isa(opts, 'matlab.io.ImportOptions')
        error('MATLAB:textio:io:NotImportOptions', ...
              'The first input must be an import options object.');
    end
end
