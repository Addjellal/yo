function tf = verLessThan(boite, version)
%VERLESSTHAN La boîte à outils est-elle plus ancienne que cette version ?
%   TF = VERLESSTHAN(BOITE,VERSION) compare la version de BOITE, désignée par
%   le nom de son dossier dans MATLAB, à VERSION, écrite 'majeur.mineur'.
%   Pour MATLAB lui-même, ISMATLABRELEASEOLDERTHAN est plus lisible.
%
%   MatLibre suit MATLAB R2024b : toutes ses boîtes répondent 24.2, la
%   version que 'matlab' porte dans cette édition.
%
%   Exemple :
%      verLessThan('matlab', '9.2')      % false
%
%   Voir aussi ISMATLABRELEASEOLDERTHAN, MATLABRELEASE, VER.
    narginchk(2, 2);
    connues = {'matlab', 'simulink', 'stateflow', 'simscape', 'aero', 'antenna', 'audio', ...
               'bioinfo', 'coder', 'comm', 'control', 'curvefit', 'daq', 'database', 'dsp', ...
               'econ', 'finance', 'fininst', 'fixedpoint', 'fuzzy', 'globaloptim', 'ident', ...
               'images', 'instrument', 'map', 'mpc', 'nav', 'nnet', 'optim', 'parallel', ...
               'pde', 'phased', 'radar', 'rf', 'rl', 'robotics', 'robust', 'signal', 'stats', ...
               'symbolic', 'vision', 'wavelet'};
    if ~any(strcmpi(boite, connues))
        error('MATLAB:verLessThan:missingToolbox', 'Toolbox ''%s'' not found.', char(boite));
    end
    demandee = sscanf(char(version), '%d.')';
    if isempty(demandee)
        error('MATLAB:verLessThan:invalidVersion', ...
              'The version must have the form major[.minor[.revision]].');
    end
    ici = [24 2 0];
    demandee(end+1:3) = 0;
    k = find(ici ~= demandee(1:3), 1);
    tf = ~isempty(k) && ici(k) < demandee(k);
end
