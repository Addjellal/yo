function mode = matlibre_mode_boite(reste)
%MATLIBRE_MODE_BOITE Le mode d'une boîte standard (interne).
%   MODE = MATLIBRE_MODE_BOITE(RESTE) n'existe pas dans MATLAB : il lit
%   le dernier argument de MSGBOX, ERRORDLG ou WARNDLG — 'non-modal',
%   'modal', 'replace', ou une structure qui porte WindowStyle et
%   Interpreter — et rend le mode en texte.
%
%   Exemple :
%      matlibre_mode_boite({'modal'})          % 'modal'
%
%   Voir aussi MSGBOX, ERRORDLG.
    mode = 'non-modal';
    if isempty(reste)
        return;
    end
    m = reste{end};
    if isstruct(m)
        if ~isfield(m, 'WindowStyle') || ~isfield(m, 'Interpreter')
            error('MATLAB:msgbox:InvalidStructure', ...
                  'The structure must have both WindowStyle and Interpreter fields.');
        end
        m = m.WindowStyle;
    end
    m = lower(char(m));
    if ~any(strcmp(m, {'non-modal', 'modal', 'replace'}))
        error('MATLAB:msgbox:InvalidCreateMode', ...
              'CreateMode must be ''non-modal'', ''modal'' or ''replace''.');
    end
    mode = m;
end
