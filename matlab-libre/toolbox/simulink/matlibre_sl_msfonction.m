function varargout = matlibre_sl_msfonction(action, varargin)
%MATLIBRE_SL_MSFONCTION Fait tourner une S-fonction de niveau 2.
%   CODE = MATLIBRE_SL_MSFONCTION('preparer',NOM,PARAMETRES,CHEMIN) crée
%   le bloc (un SIMULINK.MSFCNRUNTIMEBLOCK), y pose les paramètres —
%   block.DialogPrm(i).Data —, et appelle la S-fonction NOM, qui appelle
%   sa fonction setup : le bloc dit alors ses ports, sa période, ses
%   états et ses méthodes.
%
%   [NE,NS] = MATLIBRE_SL_MSFONCTION('ports',NOM,PARAMETRES,CHEMIN) rend
%   le nombre de ses ports d'entrée et de sortie.
%
%   DS = MATLIBRE_SL_MSFONCTION('dimensions',CODE,DE,CHEMIN) fixe les
%   dimensions de ses ports, les dynamiques (-1) prenant celles des
%   signaux DE qu'il reçoit — une sortie dynamique, celle de la première
%   entrée —, et rend celles des sorties.
%
%   X0 = MATLIBRE_SL_MSFONCTION('demarrer',CODE,CHEMIN) appelle
%   PostPropagationSetup, InitializeConditions et Start, et rend l'état
%   continu de départ.
%
%   S = MATLIBRE_SL_MSFONCTION('sorties',CODE,T,U,X), DX =
%   MATLIBRE_SL_MSFONCTION('derivees',CODE,T,U,X) et
%   MATLIBRE_SL_MSFONCTION('maj',CODE,T,U,X) appellent Outputs,
%   Derivatives et Update à l'instant T, les entrées U (une cellule, un
%   vecteur par port) et l'état continu X posés sur le bloc.
%
%   Pour les signaux de taille variable, V = MATLIBRE_SL_MSFONCTION(
%   'variables',CODE,E) dit lesquelles de ses sorties changent de taille
%   quand ses entrées E le font, MATLIBRE_SL_MSFONCTION('taille',CODE,J,D)
%   lui donne les dimensions du moment de l'entrée J, et l'action 'sorties'
%   rend en second celles de ses sorties.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      code = struct('bloc', Simulink.MSFcnRunTimeBlock);
%      class(code.bloc)                  % 'Simulink.MSFcnRunTimeBlock'
%
%   Voir aussi SIMULINK.MSFCNRUNTIMEBLOCK, ADD_BLOCK, SIM.
    switch action
        case 'preparer'
            varargout{1} = preparer(varargin{:});
        case 'ports'
            code = preparer(varargin{:});
            varargout = {code.bloc.NumInputPorts, code.bloc.NumOutputPorts};
        case 'dimensions'
            varargout{1} = dimensions(varargin{:});
        case 'demarrer'
            varargout{1} = demarrer(varargin{:});
        case 'sorties'
            [varargout{1:2}] = sorties(varargin{:});
        case 'variables'
            varargout{1} = variables(varargin{:});
        case 'taille'
            donnerTaille(varargin{:});
        case 'derivees'
            varargout{1} = derivees(varargin{:});
        case 'maj'
            maj(varargin{:});
        otherwise
            error('Simulink:blocks:SFunctionAction', 'Action inconnue : %s.', char(action));
    end
end

function code = preparer(nom, parametres, chemin)
    nom = strtrim(char(nom));
    if isempty(nom) || ~any(exist(nom) == [2 3 5 6]) %#ok<EXIST>
        error('Simulink:blocks:SFunctionNotFound', ...
              ['S-function ''%s'' of block ''%s'' cannot be found: a file ' ...
               '%s.m is required on the path.'], nom, chemin, nom);
    end
    if ~iscell(parametres)
        parametres = {parametres};
    end
    bloc = Simulink.MSFcnRunTimeBlock;
    donnees = Simulink.BlockData.empty(0, 1);
    for j = 1:numel(parametres)
        donnees(j) = Simulink.BlockData;
        donnees(j).Data = parametres{j};
    end
    bloc.DialogPrm = donnees;
    try
        feval(nom, bloc);
    catch err
        if strncmp(err.identifier, 'Simulink:', 9)
            rethrow(err);
        end
        error('Simulink:blocks:SFunctionSetupError', ...
              'S-function ''%s'' of block ''%s'' fails in setup: %s', nom, chemin, ...
              err.message);
    end
    if bloc.NumDialogPrms ~= numel(parametres)
        error('Simulink:blocks:SFunctionParameterCount', ...
              ['S-function ''%s'' of block ''%s'' expects %d parameter(s) (NumDialogPrms), ' ...
               'and the block gives it %d.'], nom, chemin, bloc.NumDialogPrms, ...
              numel(parametres));
    end
    code = struct('bloc', bloc, 'nom', nom, 'chemin', chemin);
    appeler(code, 'CheckParameters', '');
    ts = double(bloc.SampleTimes);
    if isscalar(ts)
        ts = [ts 0];
    end
    if numel(ts) ~= 2 || ~(ts(1) == -1 || ts(1) >= 0)
        error('Simulink:blocks:SFunctionSampleTime', ...
              ['S-function ''%s'' of block ''%s'' declares sample time %s: it must be ' ...
               '[period offset], [-1 0] to inherit, or [0 0] for continuous.'], nom, ...
              chemin, mat2str(ts));
    end
    code.ts = ts;
    code.direct = false;
    for j = 1:bloc.NumInputPorts
        code.direct = code.direct || logical(bloc.InputPort(j).DirectFeedthrough);
    end
    code.nc = bloc.NumContStates;
    code.maj = isfield(bloc.Methodes, 'Update');
    code.aDerivees = isfield(bloc.Methodes, 'Derivatives');
end

% Les dimensions en [lignes colonnes] : 3 est un vecteur colonne.
function d = enLignes(d)
    d = double(d);
    if isscalar(d)
        d = [d 1];
    end
end

function ds = dimensions(code, dE, chemin)
    bloc = code.bloc;
    for j = 1:bloc.NumInputPorts
        voulu = double(bloc.InputPort(j).Dimensions);
        recu = [1 1];
        if j <= numel(dE) && ~isempty(dE{j})
            recu = dE{j};
        end
        if isequal(voulu, -1)
            if recu(2) == 1
                bloc.InputPort(j).Dimensions = recu(1);
            else
                bloc.InputPort(j).Dimensions = recu;
            end
        elseif prod(enLignes(voulu)) ~= prod(recu)
            error('Simulink:blocks:SFunctionInputDimensions', ...
                  ['Input %d of S-function ''%s'' has dimensions %s, and block ' ...
                   '''%s'' receives a signal of width %d there.'], j, code.nom, mat2str(voulu), ...
                  chemin, prod(recu));
        end
    end
    ds = cell(1, bloc.NumOutputPorts);
    for j = 1:bloc.NumOutputPorts
        voulu = double(bloc.OutputPort(j).Dimensions);
        if isequal(voulu, -1)
            if bloc.NumInputPorts > 0
                voulu = bloc.InputPort(1).Dimensions;
            else
                voulu = 1;
            end
            bloc.OutputPort(j).Dimensions = voulu;
        end
        ds{j} = enLignes(voulu);
    end
    for j = 1:bloc.NumInputPorts
        bloc.InputPort(j).CurrentDimensions = bloc.InputPort(j).Dimensions;
    end
    for j = 1:bloc.NumOutputPorts
        bloc.OutputPort(j).CurrentDimensions = bloc.OutputPort(j).Dimensions;
    end
end

% Les sorties dont la taille change quand les entrées E le font : celles que
% la S-fonction déclare variables, et celles qui suivent une de ces entrées.
function v = variables(code, e)
    bloc = code.bloc;
    for j = find(e)
        if isfield(bloc.Methodes, 'SetInputPortDimensionsMode')
            f = bloc.Methodes.SetInputPortDimensionsMode;
            try
                f(bloc, j, 'Variable');
            catch err
                error('Simulink:blocks:SFunctionMethodError', ...
                      ['S-function ''%s'' of block ''%s'' fails in ' ...
                       'SetInputPortDimensionsMode: %s'], code.nom, code.chemin, err.message);
            end
        end
        if ~strcmpi(char(bloc.InputPort(j).DimensionsMode), 'Variable')
            error('Simulink:Engine:VariableSizeSignalNotSupported', ...
                  ['Input %d of S-function ''%s'' (block ''%s'') receives a variable-size ' ...
                   'signal: the S-function must accept it in its SetInputPortDimensionsMode ' ...
                   'method.'], j, code.nom, code.chemin);
        end
    end
    v = false(1, bloc.NumOutputPorts);
    for q = 1:bloc.NumOutputPorts
        v(q) = strcmpi(char(bloc.OutputPort(q).DimensionsMode), 'Variable');
    end
    for r = 1:numel(bloc.ReglesTaille)
        R = bloc.ReglesTaille(r);
        if any(e(R.entrees))
            v(R.sortie) = true;
        end
    end
end

% Un port de dimension 3 dit sa taille du moment par un nombre, un port de
% dimensions [2 3] par deux.
function donnerTaille(code, j, d)
    port = code.bloc.InputPort(j);
    if isscalar(port.Dimensions)
        d = prod(d);
    end
    port.CurrentDimensions = d;
end

function x0 = demarrer(code, chemin) %#ok<INUSD>
    bloc = code.bloc;
    appeler(code, 'PostPropagationSetup', '');
    for j = 1:bloc.NumDworks
        if isempty(bloc.Dwork(j).Data)
            bloc.Dwork(j).Data = zeros(prod(enLignes(bloc.Dwork(j).Dimensions)), 1);
        end
    end
    appeler(code, 'InitializeConditions', '');
    appeler(code, 'Start', '');
    x0 = zeros(0, 1);
    if bloc.NumContStates > 0
        x0 = double(bloc.ContStates.Data(:));
        if numel(x0) ~= bloc.NumContStates
            error('Simulink:blocks:SFunctionStateDimensions', ...
                  ['S-function ''%s'' of block ''%s'' has %d continuous state(s), and sets ' ...
                   '%d initial value(s).'], code.nom, code.chemin, bloc.NumContStates, ...
                  numel(x0));
        end
    end
end

function poser(code, t, u, x)
    bloc = code.bloc;
    bloc.CurrentTime = t;
    for j = 1:bloc.NumInputPorts
        valeur = u{j};
        d = enLignes(bloc.InputPort(j).CurrentDimensions);
        if prod(d) == numel(valeur)
            valeur = reshape(valeur, d);
        end
        bloc.InputPort(j).Data = valeur;
    end
    if bloc.NumContStates > 0 && ~isempty(x)
        bloc.ContStates.Data = x(:);
    end
end

function [s, tailles] = sorties(code, t, u, x)
    poser(code, t, u, x);
    bloc = code.bloc;
    for r = 1:numel(bloc.ReglesTaille)
        R = bloc.ReglesTaille(r);
        if isempty(R.regle)
            bloc.OutputPort(R.sortie).CurrentDimensions = ...
                bloc.InputPort(R.entrees).CurrentDimensions;
        else
            R.regle(bloc, R.sortie, R.entrees);
        end
    end
    appeler(code, 'Outputs', sprintf(' a t = %g', t));
    s = cell(1, bloc.NumOutputPorts);
    tailles = s;
    for j = 1:bloc.NumOutputPorts
        y = double(bloc.OutputPort(j).Data);
        tailles{j} = enLignes(bloc.OutputPort(j).CurrentDimensions);
        attendu = prod(tailles{j});
        if numel(y) ~= attendu
            error('Simulink:blocks:SFunctionOutputDimensions', ...
                  ['S-function ''%s'' of block ''%s'' sets %d value(s) on its output %d, ' ...
                   'of width %d, at t = %g.'], code.nom, code.chemin, numel(y), j, attendu, t);
        end
        s{j} = y(:);
    end
end

function dx = derivees(code, t, u, x)
    poser(code, t, u, x);
    appeler(code, 'Derivatives', sprintf(' a t = %g', t));
    dx = double(code.bloc.Derivatives.Data(:));
    if numel(dx) ~= code.bloc.NumContStates
        error('Simulink:blocks:SFunctionStateDimensions', ...
              ['S-function ''%s'' of block ''%s'' sets %d derivative(s) for %d continuous ' ...
               'state(s).'], code.nom, code.chemin, numel(dx), code.bloc.NumContStates);
    end
end

function maj(code, t, u, x)
    poser(code, t, u, x);
    appeler(code, 'Update', sprintf(' a t = %g', t));
end

% Une méthode enregistrée, si elle l'est ; son erreur nomme la S-fonction,
% le bloc et la méthode.
function appeler(code, nom, quand)
    bloc = code.bloc;
    if ~isfield(bloc.Methodes, nom)
        return
    end
    f = bloc.Methodes.(nom);
    try
        f(bloc);
    catch err
        if strncmp(err.identifier, 'Simulink:', 9)
            rethrow(err);
        end
        error('Simulink:blocks:SFunctionError', ...
              'S-function ''%s'' of block ''%s'' fails in %s%s: %s', code.nom, ...
              code.chemin, nom, quand, err.message);
    end
end
