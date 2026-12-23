function markSignalForStreaming(cible, varargin)
%SIMULINK.SDI.MARKSIGNALFORSTREAMING Marque un signal pour l'inspecteur.
%   SIMULINK.SDI.MARKSIGNALFORSTREAMING(BLOC,PORT,'on') journalise le signal
%   de la sortie PORT du bloc BLOC, son chemin ou sa poignée : la prochaine
%   simulation le range dans l'inspecteur. 'off' l'en retire.
%   SIMULINK.SDI.MARKSIGNALFORSTREAMING(H,'on') fait de même de la poignée H
%   d'un port ou d'un fil.
%
%   C'est la propriété DataLogging du port, que montre un badge sur le fil.
%
%   Exemple :
%      new_system('marque');
%      add_block('simulink/Sources/Sine Wave', 'marque/Onde');
%      Simulink.sdi.markSignalForStreaming('marque/Onde', 1, 'on');
%      ports = get_param('marque/Onde', 'PortHandles');
%      get_param(ports.Outport(1), 'DataLogging')         % 'on'
%      close_system('marque', 0);
%
%   Voir aussi SET_PARAM, SIMULINK.SDI.GETCURRENTSIMULATIONRUN, SIM.
    if numel(varargin) == 2
        ports = get_param(cible, 'PortHandles');
        rang = varargin{1};
        if ~(isnumeric(rang) && isscalar(rang) && rang >= 1 && rang <= numel(ports.Outport))
            error('MatLibre:sdi:Port', 'The block has no output port with this index.');
        end
        cible = ports.Outport(rang);
        etat = varargin{2};
    elseif numel(varargin) == 1
        etat = varargin{1};
        if strcmp(get_param(cible, 'Type'), 'line')
            cible = get_param(cible, 'SrcPortHandle');
        end
    else
        error('MATLAB:narginchk:notEnoughInputs', 'Not enough input arguments.');
    end
    if ~any(strcmp(char(etat), {'on', 'off'}))
        error('MatLibre:sdi:Valeur', 'The logging state must be ''on'' or ''off''.');
    end
    set_param(cible, 'DataLogging', char(etat));
end
