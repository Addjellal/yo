classdef Section < handle
%SECTION Une section d'un dictionnaire de données.
%   S = GETSECTION(DD,'Design Data') la rend. Ses entrées, celles des
%   dictionnaires que DD référence comprises :
%      E = ADDENTRY(S,NOM,VALEUR)   en ajoute une, refusée si elle existe
%      E = GETENTRY(S,NOM)          la rend, un Simulink.data.dictionary.Entry
%      DELETEENTRY(S,NOM)           la retire, partout où elle est définie ;
%                                   DELETEENTRY(S,NOM,'DataSource',DICO)
%                                   du seul dictionnaire DICO
%      OUI = EXIST(S,NOM)           dit si elle existe
%      V = EVALIN(S,EXPRESSION)     évalue avec ses entrées pour variables ;
%                                   EVALIN(S,'K = 5') change ou crée K
%      ASSIGNIN(S,NOM,VALEUR)       la change, ou la crée
%      E = FIND(S,'Name',NOM,...)   les entrées dont les propriétés valent
%                                   ces valeurs, toutes sans critère ;
%                                   '-value' cherche dans leurs valeurs,
%                                   '-regexp' fait des valeurs des motifs,
%                                   '-class', '-isa', '-property', '-and',
%                                   '-or', '-xor' et '-not' comme FINDOBJ
%      [I,X] = IMPORTFROMFILE(S,F)  y range les variables d'un fichier MAT
%                                   ou MATLAB ; I les nomme, X celles qui
%                                   existaient et se gardent, sauf avec
%                                   'existingVarsAction','overwrite'
%      EXPORTTOFILE(S,FICHIER)      écrit ses entrées dans un fichier MAT
%
%   Dans la section 'Design Data' d'un dictionnaire qui donne accès à
%   l'espace de travail de base, EXIST, EVALIN et ASSIGNIN voient aussi
%   les variables de cet espace.
%
%   Propriétés : Name, le nom de la section, en lecture seule.
%
%   Exemple :
%      f = [tempname() '.sldd'];
%      dd = Simulink.data.dictionary.create(f);
%      s = getSection(dd, 'Design Data');
%      addEntry(s, 'K', 4);
%      evalin(s, 'K * 2')                    % 8
%      assignin(s, 'K', 5);
%      getValue(getEntry(s, 'K'))            % 5
%      Simulink.data.dictionary.closeAll('-discard');
%      delete(f);
%
%   Voir aussi SIMULINK.DATA.DICTIONARY, SIMULINK.DATA.DICTIONARY.ENTRY.
    properties (SetAccess = private)
        Name = ''
    end
    properties (Hidden, SetAccess = private)
        Chemin = ''
        Jeton = 0
    end
    properties (Hidden, Dependent, SetAccess = private)
        Fichier
    end
    methods
        function s = Section(fichier, nom)
            if nargin > 0
                nom = char(nom);
                if ~any(strcmp(nom, {'Design Data', 'Configurations', 'Other Data'}))
                    error('SLDD:sldd:InvalidSection', ...
                          ['''%s'' n''est pas une section de dictionnaire : ''Design Data'', ' ...
                           '''Configurations'' ou ''Other Data''.'], nom);
                end
                s.Chemin = fichier;
                s.Jeton = matlibre_sl_dictionnaire('jeton', fichier);
                s.Name = nom;
            end
        end
        function f = get.Fichier(s)
            f = matlibre_sl_dictionnaire('verifier', s.Chemin, s.Jeton);
        end
        function e = addEntry(s, nom, valeur)
            if nargin < 3
                error('SLDD:sldd:InvalidArguments', 'ADDENTRY(S,NOM,VALEUR) : il faut une valeur.');
            end
            verifierConfiguration(s, valeur);
            matlibre_sl_dictionnaire('ecrire', s.Fichier, s.Name, nom, valeur, true);
            e = Simulink.data.dictionary.Entry(s.Fichier, s.Name, char(nom), s.Fichier);
        end
        function e = getEntry(s, nom)
            nom = char(nom);
            [~, origine] = matlibre_sl_dictionnaire('lire', s.Fichier, s.Name, nom);
            e = Simulink.data.dictionary.Entry(origine, s.Name, nom, s.Fichier);
        end
        function deleteEntry(s, nom, option, dico)
            if nargin < 3
                matlibre_sl_dictionnaire('retirer', s.Fichier, s.Name, nom);
            elseif nargin == 4 && strcmpi(char(option), 'DataSource')
                matlibre_sl_dictionnaire('retirer', s.Fichier, s.Name, nom, dico);
            else
                error('SLDD:sldd:InvalidArguments', ...
                      'DELETEENTRY(S,NOM,''DataSource'',DICTIONNAIRE).');
            end
        end
        function oui = exist(s, nom)
            oui = matlibre_sl_dictionnaire('existe', s.Fichier, s.Name, nom) || ...
                  enBase(s, char(nom));
        end
        function assignin(s, nom, valeur)
            verifierConfiguration(s, valeur);
            if ~matlibre_sl_dictionnaire('existe', s.Fichier, s.Name, nom) && enBase(s, char(nom))
                assignin('base', char(nom), valeur);
            else
                matlibre_sl_dictionnaire('ecrire', s.Fichier, s.Name, nom, valeur);
            end
        end
        function varargout = evalin(s, expression)
            expression = char(expression);
            noms = matlibre_sl_dictionnaire('entrees', s.Fichier, s.Name);
            D = struct();
            for id = unique(regexp(expression, '[A-Za-z]\w*', 'match'))
                if enBase(s, id{1})
                    D.(id{1}) = evalin('base', id{1});
                end
            end
            for k = 1:numel(noms)
                D.(noms{k}) = matlibre_sl_dictionnaire('lire', s.Fichier, s.Name, noms{k});
            end
            if nargout > 0
                try
                    apres = matlibre_sl_espace('executer', D, ...
                                               ['matlibreResultat__ = ' expression], s.Name);
                    varargout{1} = apres.matlibreResultat__;
                catch err
                    error('SLDD:sldd:EvalError', ...
                          ['L''expression ''%s'' ne s''evalue pas dans la section ''%s'' du ' ...
                           'dictionnaire : %s'], expression, s.Name, err.message);
                end
                return
            end
            try
                apres = matlibre_sl_espace('executer', D, expression, s.Name);
            catch err
                error('SLDD:sldd:EvalError', ...
                      ['Le code ''%s'' ne s''execute pas dans la section ''%s'' du ' ...
                       'dictionnaire : %s'], expression, s.Name, err.message);
            end
            for champ = fieldnames(apres).'
                n = champ{1};
                if ~isfield(D, n) || ~isequal(D.(n), apres.(n))
                    assignin(s, n, apres.(n));
                end
            end
            for k = 1:numel(noms)
                if ~isfield(apres, noms{k})
                    matlibre_sl_dictionnaire('retirer', s.Fichier, s.Name, noms{k});
                end
            end
        end
        function trouvees = find(s, varargin)
            trouvees = Simulink.data.dictionary.Entry.empty(1, 0);
            for nom = matlibre_sl_dictionnaire('entrees', s.Fichier, s.Name)
                trouvees(end + 1) = getEntry(s, nom{1}); %#ok<AGROW>
            end
            trouvees = matlibre_sl_filtrer(trouvees, varargin);
        end
        function [importees, existantes] = importFromFile(s, fichier, option, action)
            if nargin < 3
                action = 'none';
            elseif nargin ~= 4 || ~strcmpi(char(option), 'existingVarsAction')
                error('SLDD:sldd:InvalidArguments', ...
                      'IMPORTFROMFILE(S,FICHIER,''existingVarsAction'',ACTION).');
            end
            fichier = char(fichier);
            [~, ~, ext] = fileparts(fichier);
            if isempty(ext)
                fichier = [fichier '.mat'];
            end
            try
                if strcmpi(ext, '.m')
                    contenu = matlibre_sl_espace('executer', struct(), fileread(fichier), ...
                                                 fichier);
                else
                    contenu = load(fichier, '-mat');
                end
            catch err
                error('SLDD:sldd:ImportFailed', ...
                      'Le fichier ''%s'' ne se lit pas : %s', fichier, err.message);
            end
            cellfun(@(v) verifierConfiguration(s, v), struct2cell(contenu));
            [importees, existantes] = matlibre_sl_importer(s.Fichier, s.Name, ...
                fieldnames(contenu).', struct2cell(contenu).', action, nargout < 2);
        end
        function exportToFile(s, fichier)
            fichier = char(fichier);
            [~, ~, ext] = fileparts(fichier);
            if isempty(ext)
                fichier = [fichier '.mat'];
            elseif ~strcmpi(ext, '.mat')
                error('SLDD:sldd:ExportFailed', ...
                      'EXPORTTOFILE n''ecrit que des fichiers MAT ; pas ''%s''.', fichier);
            end
            contenu = struct();
            for nom = matlibre_sl_dictionnaire('entrees', s.Fichier, s.Name)
                contenu.(nom{1}) = matlibre_sl_dictionnaire('lire', s.Fichier, s.Name, nom{1});
            end
            save(fichier, '-struct', 'contenu');
        end
        function disp(s)
            fprintf('  Section with properties:\n\n    Name: ''%s''\n\n', s.Name);
        end
    end
    methods (Access = private)
        function oui = enBase(s, nom)
            % une variable que l'espace de base prête à la section
            oui = strcmp(s.Name, 'Design Data') && isvarname(nom) && ...
                  matlibre_sl_dictionnaire('acces', s.Fichier) && ...
                  evalin('base', sprintf('exist(''%s'', ''var'')', nom)) == 1;
        end
        function verifierConfiguration(s, valeur)
            if strcmp(s.Name, 'Configurations') && ~isa(valeur, 'Simulink.ConfigSet')
                error('SLDD:sldd:InvalidConfigurationEntry', ...
                      ['La section Configurations ne range que des jeux de configuration ' ...
                       '(Simulink.ConfigSet) ; pas %s.'], class(valeur));
            end
        end
    end
end
