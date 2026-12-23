classdef Mask < handle
%SIMULINK.MASK Le masque d'un bloc : ses paramètres, son code, son icône.
%   M = SIMULINK.MASK.CREATE(BLOC) pose un masque vide sur un bloc de la
%   session, désigné par son chemin ou sa poignée. Un bloc déjà masqué est
%   une erreur. M = SIMULINK.MASK.GET(BLOC) rend le masque du bloc, vide
%   s'il n'en a pas.
%
%   M.ADDPARAMETER(NOM,VALEUR,...) ajoute un paramètre : Type ('edit',
%   'checkbox', 'popup', 'combobox', 'listbox', 'promote'...), Name, Prompt,
%   Value, TypeOptions (les choix d'un menu), Evaluate, Tunable, Enabled,
%   Visible... Sans rien, c'est un champ d'édition nommé ParameterN.
%   M.INSERTPARAMETER(RANG,...) l'insère à son rang, M.GETPARAMETER(NOM) le
%   rend — voir SIMULINK.MASKPARAMETER —, M.REMOVEPARAMETER(NOM ou RANG) le
%   retire, M.REMOVEALLPARAMETERS les retire tous. M.PARAMETERS les donne
%   tous, M.NUMPARAMETERS leur nombre.
%
%   Le bloc masqué et ceux qu'il contient nomment ces paramètres dans les
%   leurs : un gain réglé sur 'K' vaut le K du masque. Un menu ('popup')
%   qui s'évalue vaut le rang de son choix, une case à cocher 0 ou 1.
%
%   Les réglages du masque sont des propriétés :
%      Type, Description, Help    ce que dit la boîte de dialogue
%      Initialization             du code, exécuté dans l'espace du masque
%                                 avant chaque simulation ; les variables
%                                 qu'il pose y restent. GCB y est le bloc.
%      SelfModifiable             'on' : ce code peut changer le contenu
%                                 d'un bloc lié à une bibliothèque
%      Display                    les commandes de dessin de l'icône : disp,
%                                 text, plot, patch, color, port_label...
%      IconUnits                  'autoscale', 'normalized' ou 'pixels'
%      IconFrame, IconOpaque, IconRotate, PortRotate, RunInitForIconRedraw,
%      CallbackFile, BlockDVGIcon
%   M.SET(NOM,VALEUR,...) en règle plusieurs à la fois. Ce sont aussi les
%   paramètres MaskType, MaskInitialization... de GET_PARAM et SET_PARAM.
%
%   M.GETWORKSPACEVARIABLES rend les variables de l'espace du masque (Name,
%   Value) ; M.COPY(SOURCE) prend le masque SOURCE à la place du sien ;
%   M.DELETE démasque le bloc ; M.GETOWNER rend la poignée du bloc ;
%   M.ISMASKWITHDIALOG dit si le masque a des paramètres.
%
%   Ce qui manque : les contrôles de dialogue (addDialogControl), les
%   contraintes, les identifiants de ports et getWorkspace. Les rappels des
%   paramètres (Callback) se gardent et s'enregistrent, mais ne tournent
%   pas.
%
%   Exemple :
%      bdclose('all');
%      new_system('masques');
%      add_block('simulink/Math Operations/Gain', 'masques/double', 'Gain', '2*K');
%      m = Simulink.Mask.create('masques/double');
%      m.addParameter('Name', 'K', 'Prompt', 'Moitié du gain', 'Value', '3');
%      set_param('masques/double', 'K', '5');
%      m.getParameter('K').Value           % '5'
%      m.numParameters                     % 1
%      bdclose('all');
%
%   Voir aussi SIMULINK.MASKPARAMETER, SET_PARAM, GET_PARAM, GCB.
    properties (Hidden)
        Poignee = []
    end
    properties (Dependent)
        Type
        Description
        Help
        Initialization
        SelfModifiable
        Display
        IconFrame
        IconOpaque
        RunInitForIconRedraw
        IconRotate
        PortRotate
        IconUnits
        CallbackFile
        BlockDVGIcon
        SaveCallbackFileWithModel
        Parameters
    end
    methods (Static)
        function m = create(bloc)
            b = lire(bloc);
            if matlibre_sl_masque('masque', b)
                error('Simulink:Masking:BlockAlreadyMasked', 'Block ''%s'' is already masked.', ...
                      getfullname(bloc));
            end
            matlibre_sl_masque('ranger', bloc, matlibre_sl_masque('regler', b, 'Mask', 'on'));
            m = Simulink.Mask(bloc);
        end

        function m = get(bloc)
            b = lire(bloc);
            m = [];
            if matlibre_sl_masque('masque', b)
                m = Simulink.Mask(bloc);
            end
        end
    end
    methods
        function m = Mask(bloc)
            if nargin > 0
                m.Poignee = get_param(bloc, 'Handle');
            end
        end

        function v = get.Type(m), v = m.reglage('MaskType'); end
        function set.Type(m, v), m.regler('MaskType', v); end
        function v = get.Description(m), v = m.reglage('MaskDescription'); end
        function set.Description(m, v), m.regler('MaskDescription', v); end
        function v = get.Help(m), v = m.reglage('MaskHelp'); end
        function set.Help(m, v), m.regler('MaskHelp', v); end
        function v = get.Initialization(m), v = m.reglage('MaskInitialization'); end
        function set.Initialization(m, v), m.regler('MaskInitialization', v); end
        function v = get.SelfModifiable(m), v = m.reglage('MaskSelfModifiable'); end
        function set.SelfModifiable(m, v), m.regler('MaskSelfModifiable', v); end
        function v = get.Display(m), v = m.reglage('MaskDisplay'); end
        function set.Display(m, v), m.regler('MaskDisplay', v); end
        function v = get.IconFrame(m), v = m.reglage('MaskIconFrame'); end
        function set.IconFrame(m, v), m.regler('MaskIconFrame', v); end
        function v = get.IconOpaque(m), v = m.reglage('MaskIconOpaque'); end
        function set.IconOpaque(m, v), m.regler('MaskIconOpaque', v); end
        function v = get.RunInitForIconRedraw(m), v = m.reglage('MaskRunInitForIconRedraw'); end
        function set.RunInitForIconRedraw(m, v), m.regler('MaskRunInitForIconRedraw', v); end
        function v = get.IconRotate(m), v = m.reglage('MaskIconRotate'); end
        function set.IconRotate(m, v), m.regler('MaskIconRotate', v); end
        function v = get.PortRotate(m), v = m.reglage('MaskPortRotate'); end
        function set.PortRotate(m, v), m.regler('MaskPortRotate', v); end
        function v = get.IconUnits(m), v = m.reglage('MaskIconUnits'); end
        function set.IconUnits(m, v), m.regler('MaskIconUnits', v); end
        function v = get.CallbackFile(m), v = m.reglage('MaskCallbackFile'); end
        function set.CallbackFile(m, v), m.regler('MaskCallbackFile', v); end
        function v = get.BlockDVGIcon(m), v = m.libre('BlockDVGIcon', ''); end
        function set.BlockDVGIcon(m, v), m.poserLibre('BlockDVGIcon', char(v)); end
        function v = get.SaveCallbackFileWithModel(m)
            v = m.libre('SaveCallbackFileWithModel', 'off');
        end
        function set.SaveCallbackFileWithModel(m, v)
            m.poserLibre('SaveCallbackFileWithModel', ...
                         matlibre_sl_parametre('choix', v, 'SaveCallbackFileWithModel', ...
                                               {'off', 'on'}));
        end

        function P = get.Parameters(m)
            description = matlibre_sl_masque('decrire', m.bloc());
            P = Simulink.MaskParameter.empty(1, 0);
            for k = 1:numel(description)
                P(k) = Simulink.MaskParameter(m.Poignee, description(k).Name);
            end
        end
        function set.Parameters(~, ~)
            % M.Parameters(2).Value = '3' a déjà réglé le paramètre : c'est
            % un objet « handle ». Il n'y a rien à ranger ici.
        end

        function set(m, varargin)
            if mod(numel(varargin), 2) ~= 0
                error('Simulink:Masking:Arguments', ...
                      'The properties of a mask must be name-value pairs.');
            end
            for k = 1:2:numel(varargin)
                m.(char(varargin{k})) = varargin{k + 1};
            end
        end

        function p = addParameter(m, varargin)
            p = m.insertParameter(m.numParameters() + 1, varargin{:});
        end

        function p = insertParameter(m, rang, varargin)
            b = m.bloc();
            P = matlibre_sl_masque('decrire', b);
            if ~(isnumeric(rang) && isscalar(rang) && rang == floor(rang) && rang >= 1 && ...
                 rang <= numel(P) + 1)
                error('Simulink:Masking:InvalidIndex', ...
                      'The index of a mask parameter must be an integer from 1 to %d.', ...
                      numel(P) + 1);
            end
            neuf = matlibre_sl_masque('commencer', b, varargin{:});
            P = [P(1:rang - 1), neuf, P(rang:end)];
            matlibre_sl_masque('ranger', m.Poignee, matlibre_sl_masque('poserListe', b, P));
            p = Simulink.MaskParameter(m.Poignee, neuf.Name);
        end

        function p = getParameter(m, nom)
            P = matlibre_sl_masque('decrire', m.bloc());
            p = [];
            if any(strcmp({P.Name}, char(nom)))
                p = Simulink.MaskParameter(m.Poignee, char(nom));
            end
        end

        function reussi = removeParameter(m, lequel)
            b = m.bloc();
            P = matlibre_sl_masque('decrire', b);
            if isnumeric(lequel)
                k = lequel;
            else
                k = find(strcmp({P.Name}, char(lequel)), 1);
            end
            reussi = isscalar(k) && k >= 1 && k <= numel(P) && k == floor(k);
            if reussi
                P(k) = [];
                matlibre_sl_masque('ranger', m.Poignee, matlibre_sl_masque('poserListe', b, P));
            end
        end

        function removeAllParameters(m)
            b = m.bloc();
            P = matlibre_sl_masque('decrire', b);
            matlibre_sl_masque('ranger', m.Poignee, ...
                               matlibre_sl_masque('poserListe', b, P([])));
        end

        function n = numParameters(m)
            n = numel(matlibre_sl_masque('variables', m.bloc()));
        end

        function copy(m, source)
            matlibre_sl_masque('ranger', m.Poignee, ...
                               matlibre_sl_masque('copier', m.bloc(), source.bloc()));
        end

    end
    % Sealed : une méthode delete scellée n'est pas un destructeur (page
    % « Handle Class Destructor »). Le masque vit dans son bloc, et ne
    % disparaît pas avec la variable qui le désigne.
    methods (Sealed)
        function delete(m)
            if ~isempty(m.Poignee)
                matlibre_sl_masque('ranger', m.Poignee, ...
                                   matlibre_sl_masque('demasquer', m.bloc()));
                m.Poignee = [];
            end
        end
    end
    methods

        function h = getOwner(m)
            h = m.Poignee;
        end

        function S = getWorkspaceVariables(m)
            m.bloc();    % une erreur si le masque n'existe plus
            S = get_param(m.Poignee, 'MaskWSVariables');
        end

        function oui = isMaskWithDialog(m)
            oui = m.numParameters() > 0;
        end

        function oui = isSimpleMask(~)
            oui = false;   % un masque sans paramètre mais avec d'autres contrôles
        end
    end
    methods (Hidden)
        function b = bloc(m)
            if isempty(m.Poignee)
                error('Simulink:Masking:InvalidMask', 'This mask has been deleted.');
            end
            b = lire(m.Poignee);
            if ~matlibre_sl_masque('masque', b)
                error('Simulink:Masking:InvalidMask', 'Block ''%s'' is no longer masked.', b.nom);
            end
        end

        function v = reglage(m, nom)
            v = matlibre_sl_masque('reglage', m.bloc(), nom);
        end

        function regler(m, nom, v)
            matlibre_sl_masque('ranger', m.Poignee, matlibre_sl_masque('regler', m.bloc(), nom, v));
        end

        function v = libre(m, nom, defaut)
            b = m.bloc();
            v = defaut;
            if isfield(b.parametres, nom)
                v = b.parametres.(nom);
            end
        end

        function poserLibre(m, nom, v)
            b = m.bloc();
            b.parametres.(nom) = v;
            matlibre_sl_masque('ranger', m.Poignee, b);
        end
    end
end

function b = lire(objet)
    b = matlibre_sl_masque('lu', objet);
    if isempty(b)
        error('Simulink:Commands:InvSimulinkObjectName', 'Invalid Simulink object name: ''%s''.', ...
              char(string(objet)));
    end
end
