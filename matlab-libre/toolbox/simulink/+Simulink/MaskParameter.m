classdef MaskParameter < handle
%SIMULINK.MASKPARAMETER Un paramètre du masque d'un bloc.
%   Les masques le rendent : P = M.GETPARAMETER('K'), M.PARAMETERS(1), ou
%   M.ADDPARAMETER(...) — voir SIMULINK.MASK. L'objet désigne le paramètre :
%   ce qu'on y règle change le bloc.
%
%      Name          son nom, celui d'une variable de l'espace du masque
%      Prompt        ce que dit la boîte de dialogue
%      Value         sa valeur, en texte
%      Type          'edit', 'checkbox', 'popup', 'combobox', 'listbox',
%                    'promote'...
%      TypeOptions   les choix d'un menu ; pour 'promote', les paramètres
%                    réglés d'un coup, {'bloc/Gain','autre/Gain'}
%      Evaluate      'on' : la valeur s'évalue ; 'off' : c'est le texte
%      Tunable       'on', 'off' ou 'run-to-run'
%      Enabled, Visible, ReadOnly, Hidden, NeverSave, ShowTooltip
%      Callback, TabName, Alias, ConstraintName
%   P.SET(NOM,VALEUR,...) en règle plusieurs à la fois.
%
%   Callback, TabName, Alias et ConstraintName se gardent avec le modèle,
%   sans autre effet.
%
%   Exemple :
%      bdclose('all');
%      new_system('masques');
%      add_block('simulink/Math Operations/Gain', 'masques/g', 'Gain', 'choix*10');
%      m = Simulink.Mask.create('masques/g');
%      p = m.addParameter('Name', 'choix', 'Type', 'popup', ...
%                         'TypeOptions', {'dix', 'vingt'});
%      p.Value = 'vingt';
%      get_param('masques/g', 'choix')      % 'vingt'
%      m.getWorkspaceVariables.Value        % 2, le rang du choix
%      bdclose('all');
%
%   Voir aussi SIMULINK.MASK, GET_PARAM, SET_PARAM.
    properties (Hidden)
        Poignee = []
        Cle = ''
    end
    properties (Dependent)
        Type
        TypeOptions
        Name
        Prompt
        Value
        ConstraintName
        Evaluate
        Tunable
        ReadOnly
        Hidden
        NeverSave
        Enabled
        Visible
        ShowTooltip
        Callback
        TabName
        Alias
    end
    methods
        function p = MaskParameter(poignee, nom)
            if nargin > 0
                p.Poignee = poignee;
                p.Cle = nom;
            end
        end

        function v = get.Type(p), v = p.champ('Type'); end
        function set.Type(p, v), p.poser('Type', v); end
        function v = get.TypeOptions(p), v = p.champ('TypeOptions'); end
        function set.TypeOptions(p, v), p.poser('TypeOptions', v); end
        function v = get.Name(p), v = p.champ('Name'); end
        function set.Name(p, v), p.poser('Name', v); end
        function v = get.Prompt(p), v = p.champ('Prompt'); end
        function set.Prompt(p, v), p.poser('Prompt', v); end
        function v = get.Value(p), v = p.champ('Value'); end
        function set.Value(p, v), p.poser('Value', v); end
        function v = get.ConstraintName(p), v = p.champ('ConstraintName'); end
        function set.ConstraintName(p, v), p.poser('ConstraintName', v); end
        function v = get.Evaluate(p), v = p.champ('Evaluate'); end
        function set.Evaluate(p, v), p.poser('Evaluate', v); end
        function v = get.Tunable(p), v = p.champ('Tunable'); end
        function set.Tunable(p, v), p.poser('Tunable', v); end
        function v = get.ReadOnly(p), v = p.champ('ReadOnly'); end
        function set.ReadOnly(p, v), p.poser('ReadOnly', v); end
        function v = get.Hidden(p), v = p.champ('Hidden'); end
        function set.Hidden(p, v), p.poser('Hidden', v); end
        function v = get.NeverSave(p), v = p.champ('NeverSave'); end
        function set.NeverSave(p, v), p.poser('NeverSave', v); end
        function v = get.Enabled(p), v = p.champ('Enabled'); end
        function set.Enabled(p, v), p.poser('Enabled', v); end
        function v = get.Visible(p), v = p.champ('Visible'); end
        function set.Visible(p, v), p.poser('Visible', v); end
        function v = get.ShowTooltip(p), v = p.champ('ShowTooltip'); end
        function set.ShowTooltip(p, v), p.poser('ShowTooltip', v); end
        function v = get.Callback(p), v = p.champ('Callback'); end
        function set.Callback(p, v), p.poser('Callback', v); end
        function v = get.TabName(p), v = p.champ('TabName'); end
        function set.TabName(p, v), p.poser('TabName', v); end
        function v = get.Alias(p), v = p.champ('Alias'); end
        function set.Alias(p, v), p.poser('Alias', v); end

        function set(p, varargin)
            if mod(numel(varargin), 2) ~= 0
                error('Simulink:Masking:Arguments', ...
                      'The properties of a mask parameter must be name-value pairs.');
            end
            for k = 1:2:numel(varargin)
                p.(char(varargin{k})) = varargin{k + 1};
            end
        end
    end
    methods (Hidden)
        function [b, P, k] = lire(p)
            b = matlibre_sl_masque('lu', p.Poignee);
            P = struct('Name', {});
            if ~isempty(b)
                P = matlibre_sl_masque('decrire', b);
            end
            k = find(strcmp({P.Name}, p.Cle), 1);
            if isempty(k)
                error('Simulink:Masking:InvalidParameter', ...
                      'The mask has no longer a parameter named ''%s''.', p.Cle);
            end
        end

        function v = champ(p, nom)
            [~, P, k] = p.lire();
            v = P(k).(nom);
        end

        function poser(p, nom, v)
            [b, P, k] = p.lire();
            if strcmp(nom, 'Value') && ~iscell(v)
                b = matlibre_sl_masque('poser', b, p.Cle, v);
            else
                if strcmp(nom, 'Name') && any(strcmp({P([1:k - 1, k + 1:end]).Name}, char(v)))
                    error('Simulink:Masking:DuplicateParameterName', ...
                          'The mask already has a parameter named ''%s''.', char(v));
                end
                if strcmp(nom, 'Name')
                    matlibre_sl_masque('verifierNom', b, char(v));
                end
                P(k) = matlibre_sl_masque('champ', P(k), nom, v);
                b = matlibre_sl_masque('poserListe', b, P);
            end
            matlibre_sl_masque('ranger', p.Poignee, b);
            if strcmp(nom, 'Name')
                p.Cle = char(v);
            end
        end
    end
end
