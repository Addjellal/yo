classdef Entry < handle
%ENTRY Une entrée d'un dictionnaire de données.
%   E = GETENTRY(SECTION,NOM) la rend. GETVALUE(E) rend sa valeur,
%   SETVALUE(E,V) la change — comme E.Value —, DELETEENTRY(E) la retire,
%   DISCARDCHANGES(E) lui rend sa valeur écrite.
%
%   Propriétés : Name, son nom, et DataSource, le fichier du dictionnaire
%   qui la définit : les changer renomme l'entrée, ou la fait passer dans
%   un autre dictionnaire de la même hiérarchie ; Value ; et, en lecture
%   seule, Status, 'New', 'Modified', 'Unchanged' ou 'Deleted' au regard
%   de ce qui est écrit ; LastModified, l'instant du dernier changement,
%   en temps universel, et LastModifiedBy, son auteur. D'une entrée
%   retirée, seul Status se lit encore.
%
%   FIND(E,...) cherche dans un tableau d'entrées, avec les critères de
%   FIND(SECTION,...). SHOWCHANGES(E) affiche l'entrée telle qu'elle est
%   écrite et telle qu'elle est.
%
%   Exemple :
%      f = [tempname() '.sldd'];
%      dd = Simulink.data.dictionary.create(f);
%      e = addEntry(getSection(dd, 'Design Data'), 'K', 1);
%      e.Status                              % 'New'
%      saveChanges(dd);
%      setValue(e, 7);
%      e.Status                              % 'Modified'
%      e.Value                               % 7
%      Simulink.data.dictionary.closeAll('-discard');
%      delete(f);
%
%   Voir aussi SIMULINK.DATA.DICTIONARY.SECTION, SIMULINK.DATA.DICTIONARY.
    properties (Dependent)
        Name
        Value
        DataSource
    end
    properties (Dependent, SetAccess = private)
        LastModified
        LastModifiedBy
        Status
    end
    properties (Hidden, SetAccess = private)
        Chemin = ''
        Section = ''
        Nom = ''
        Racine = ''
        Jeton = 0
    end
    properties (Hidden, Dependent, SetAccess = private)
        Fichier
    end
    methods
        function e = Entry(fichier, section, nom, racine)
            if nargin > 0
                e.Chemin = fichier;
                e.Jeton = matlibre_sl_dictionnaire('jeton', fichier);
                e.Racine = racine;
                e.Section = section;
                e.Nom = nom;
            end
        end
        function f = get.Fichier(e)
            f = matlibre_sl_dictionnaire('verifier', e.Chemin, e.Jeton);
        end
        function v = get.Name(e)
            exiger(e);
            v = e.Nom;
        end
        function set.Name(e, nom)
            nom = char(nom);
            if strcmp(nom, e.Nom)
                return
            end
            if matlibre_sl_dictionnaire('existe', e.Racine, e.Section, nom)
                error('SLDD:sldd:DuplicateEntry', ...
                      'La section ''%s'' porte deja une entree ''%s''.', e.Section, nom);
            end
            v = getValue(e);
            matlibre_sl_dictionnaire('ecrire', e.Fichier, e.Section, nom, v, true);
            matlibre_sl_dictionnaire('retirer', e.Fichier, e.Section, e.Nom);
            e.Nom = nom;
        end
        function v = get.Value(e)
            v = getValue(e);
        end
        function set.Value(e, v)
            setValue(e, v);
        end
        function v = get.DataSource(e)
            exiger(e);
            [~, base, ext] = fileparts(e.Fichier);
            v = [base ext];
        end
        function set.DataSource(e, vers)
            exiger(e);
            e.Chemin = matlibre_sl_dictionnaire('deplacer', e.Racine, e.Fichier, e.Section, ...
                                                e.Nom, char(vers));
            e.Jeton = matlibre_sl_dictionnaire('jeton', e.Chemin);
        end
        function v = get.Status(e)
            v = matlibre_sl_dictionnaire('statut', e.Fichier, e.Section, e.Nom);
        end
        function v = get.LastModified(e)
            exiger(e);
            v = matlibre_sl_dictionnaire('date', e.Fichier, e.Section, e.Nom);
        end
        function v = get.LastModifiedBy(e)
            exiger(e);
            v = matlibre_sl_dictionnaire('auteur', e.Fichier, e.Section, e.Nom);
        end
        function v = getValue(e)
            exiger(e);
            v = matlibre_sl_dictionnaire('lire', e.Fichier, e.Section, e.Nom);
        end
        function setValue(e, v)
            if strcmp(e.Section, 'Configurations') && ~isa(v, 'Simulink.ConfigSet')
                error('SLDD:sldd:InvalidConfigurationEntry', ...
                      ['La section Configurations ne range que des jeux de configuration ' ...
                       '(Simulink.ConfigSet) ; pas %s.'], class(v));
            end
            exiger(e);
            matlibre_sl_dictionnaire('ecrire', e.Fichier, e.Section, e.Nom, v);
        end
        function deleteEntry(e)
            exiger(e);
            [~, base, ext] = fileparts(e.Fichier);
            matlibre_sl_dictionnaire('retirer', e.Fichier, e.Section, e.Nom, [base ext]);
        end
        function discardChanges(e)
            matlibre_sl_dictionnaire('rendre', e.Fichier, e.Section, e.Nom);
        end
        function trouvees = find(e, varargin)
            trouvees = matlibre_sl_filtrer(e, varargin);
        end
        function showChanges(e)
            statut = e.Status;
            fprintf('  Entree ''%s'' : %s\n\n', e.Nom, statut);
            if ~strcmp(statut, 'New')
                fprintf('  Ecrite :\n\n');
                disp(matlibre_sl_dictionnaire('ecrite', e.Fichier, e.Section, e.Nom));
            end
            if ~strcmp(statut, 'Deleted')
                fprintf('  Maintenant :\n\n');
                disp(getValue(e));
            end
        end
        function disp(e)
            for k = 1:numel(e)
                x = e(k);
                fprintf('  Entry with properties:\n\n');
                if strcmp(x.Status, 'Deleted')
                    fprintf('            Status: ''Deleted''\n\n');
                    continue
                end
                v = x.Value;
                if (isnumeric(v) || islogical(v) || ischar(v)) && numel(v) <= 30 && ismatrix(v)
                    texte = mat2str(v);
                else
                    texte = sprintf('[%s %s]', strjoin(arrayfun(@num2str, size(v), ...
                                    'UniformOutput', false), 'x'), class(v));
                end
                fprintf('              Name: ''%s''\n             Value: %s\n', x.Name, texte);
                fprintf('        DataSource: ''%s''\n', x.DataSource);
                fprintf('      LastModified: ''%s''\n', x.LastModified);
                fprintf('    LastModifiedBy: ''%s''\n', x.LastModifiedBy);
                fprintf('            Status: ''%s''\n\n', x.Status);
            end
        end
    end
    methods (Access = private)
        function exiger(e)
            if strcmp(matlibre_sl_dictionnaire('statut', e.Fichier, e.Section, e.Nom), 'Deleted')
                error('SLDD:sldd:EntryNotFound', ...
                      'L''entree ''%s'' a ete retiree de la section ''%s''.', e.Nom, e.Section);
            end
        end
    end
end
