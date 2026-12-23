function [id, rang, ids] = createRun(varargin)
%SIMULINK.SDI.CREATERUN Crée un passage dans le Simulation Data Inspector.
%   ID = SIMULINK.SDI.CREATERUN crée un passage vide et sans nom, et rend
%   son identifiant ; ID = SIMULINK.SDI.CREATERUN(NOM) lui donne un nom.
%   ID = SIMULINK.SDI.CREATERUN(V) importe la variable V, une TIMESERIES ou
%   un Simulink.SimulationData.Dataset : le passage prend le nom de la
%   timeseries, ou celui de la variable.
%   ID = SIMULINK.SDI.CREATERUN(NOM,"vars",V1,V2,...) en importe plusieurs.
%   ID = SIMULINK.SDI.CREATERUN(NOM,"namevalue",SOURCES,VALEURS) importe
%   celles de la cellule VALEURS ; la cellule SOURCES dit d'où elles
%   viennent (RootSource, TimeSource, DataSource).
%   ID = SIMULINK.SDI.CREATERUN(NOM,"file",FICHIER) importe les variables
%   d'un fichier .mat, le seul format que MatLibre lise ici ; si le fichier
%   porte plusieurs passages, ID est la colonne de leurs identifiants.
%   [ID,RANG,IDS] = SIMULINK.SDI.CREATERUN(...) rend aussi le rang du
%   passage et les identifiants des signaux importés.
%
%   Une variable peut aussi être une structure de timeseries — un bus —,
%   une structure à champs time et signals, ou un Simulink.SimulationOutput.
%   Un signal de moins de quatre canaux devient un signal par canal.
%
%   Exemple :
%      t = (0:0.1:5).';
%      s = timeseries(sin(t), t, 'Name', 'sinus');
%      c = timeseries(cos(t), t, 'Name', 'cosinus');
%      [id, rang, ids] = Simulink.sdi.createRun('Ondes', 'vars', s, c);
%      numel(ids)                    % 2
%      Simulink.sdi.getSignal(ids(2)).Name      % 'cosinus'
%      Simulink.sdi.deleteRun(id);
%
%   Voir aussi SIMULINK.SDI.ADDTORUN, SIMULINK.SDI.GETRUN,
%   SIMULINK.SDI.RUN, SIMULINK.SDI.VIEW.
    noms = cell(1, nargin);
    for k = 1:nargin
        noms{k} = inputname(k);
    end
    [id, rang, ids] = matlibre_sdi_nouveau(noms, varargin{:});
end
