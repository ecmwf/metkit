.. _PyMetkit_Encoder:

GRIB2 Encoder
=============

``pymetkit.encoder`` provides the GRIB encoding step of the MARS pipeline:
:class:`~pymetkit.encoder.mars2grib.Mars2Grib` encodes field values as a GRIB2 message,
described by ``mars`` (and optionally ``misc``) dictionaries.

The encoder requires mars2grib to be included in the ``metkit`` build
(``ENABLE_MARS2GRIB``, see :ref:`installation-label`).

Mars2Grib
---------

.. autoapiclass:: pymetkit.encoder.mars2grib.Mars2Grib
   :members:

Encoding GRIB
-------------

:class:`~pymetkit.encoder.mars2grib.Mars2Grib.encode` takes the values and the dictionaries
describing them, and returns the encoded GRIB2 message as bytes. The keys it reads are
listed in :ref:`PyMetkit_Encoder_Keys`. See :ref:`PyMetkit_Encoder_Examples` for example
encoding for several kinds of products.

The ``mars`` and ``misc`` dictionaries carry typed values that the encoder needs
internally. ``misc`` is optional and defaults to empty. Passing a
:class:`~pymetkit.MarsRequest` is not supported: it normalises all values to strings,
which the encoder rejects.

.. _PyMetkit_Encoder_Keys:

Dictionary keys
---------------

The tables below list the keys that :class:`~pymetkit.encoder.mars2grib.Mars2Grib` reads
from the ``mars`` and ``misc`` dictionaries. A key is only read when the product needs it:
for example ``channel`` only for satellite products, and the cluster keys only for
cluster products. Where two types are listed, either is accepted. Keys typed ``float``
also accept an ``int``, and keys typed ``list[float]`` also accept a list of ``int``.
Keys typed ``int`` do not accept a ``float``.

MARS dictionary
~~~~~~~~~~~~~~~

.. collapse:: Show the MARS dictionary keys

   .. list-table::
      :header-rows: 1
      :widths: 22 18 60

      * - Key
        - Type
        - Description
      * - ``activity``
        - ``str``
        - DestinE activity.
      * - ``anoffset``
        - ``int``
        - Offset to the end of the 4D-Var analysis window. If present, the product is
          encoded as an analysis.
      * - ``channel``
        - ``int``
        - Satellite instrument channel (satellite and brightness-temperature products).
      * - ``chem``
        - ``int``
        - Chemical species ID, mapped to the GRIB composition keys.
      * - ``class``
        - ``str``
        - MARS class. Used to work out production status, generating process, ensemble and
          long-range settings.
      * - ``coeffindex``
        - ``int``
        - Fourier coefficient index (model-error products).
      * - ``dataset``
        - ``str``
        - DestinE dataset. If present, DestinE local keys are encoded.
      * - ``date``
        - ``int`` or ``str``
        - Reference date: ``YYYYMMDD``, or ``YYYY-MM-DD`` as a string.
      * - ``direction``
        - ``int``
        - Wave direction number (wave spectra).
      * - ``domain``
        - ``str``
        - Cluster domain. Only ``h`` is supported for cluster products.
      * - ``experiment``
        - ``str``
        - DestinE experiment.
      * - ``expver``
        - ``str``
        - Experiment version. Also used for ``productionStatusOfProcessedData``.
      * - ``fcmonth``
        - ``int`` or ``str``
        - Forecast month (long-range / seasonal).
      * - ``frequency``
        - ``int``
        - Wave frequency number (wave spectra).
      * - ``generation``
        - ``int``
        - DestinE generation.
      * - ``grid``
        - ``str``
        - Target grid, e.g. ``N200`` (a post-processing key, not classic MARS). Sets the
          grid description (section 3), the shape of the Earth and the default spectral
          subset truncation.
      * - ``hdate``
        - ``int`` or ``str``
        - Hindcast date: ``YYYYMMDD``, or ``YYYY-MM-DD`` as a string.
      * - ``ident``
        - ``int``
        - Satellite identifier.
      * - ``instrument``
        - ``int``
        - Satellite instrument type.
      * - ``iteration``
        - ``int``
        - Iteration number.
      * - ``levelist``
        - ``int`` or ``float``
        - Level value. On ``levtype=pl`` it is read as a ``float`` in hPa (converted to Pa);
          on other level types it must be an ``int``.
      * - ``levtype``
        - ``str``
        - Level type (``sfc``, ``pl``, ``ml``, ...). Sets the level encoding and the default
          ``bitsPerValue``.
      * - ``method``
        - ``int``
        - Method number (long-range).
      * - ``model``
        - ``str``
        - Model identifier (DestinE; ``backgroundProcess``).
      * - ``month``
        - ``int`` or ``str``
        - Month, 1-12 or a month name.
      * - ``number``
        - ``int``
        - Ensemble member number. Also the cluster ID for cluster products and the component
          index for model-error products.
      * - ``origin``
        - ``str``
        - Originating centre. Optional, defaults to ``ecmf``.
      * - ``packing``
        - ``str``
        - Packing type (a post-processing key, not classic MARS). Sets the data
          section (section 5).
      * - ``param``
        - ``int``
        - MARS parameter ID. Decides most of the product layout and the default
          ``bitsPerValue``.
      * - ``quantile``
        - ``str``
        - Quantile as ``<value>:<total>``, e.g. ``3:10``.
      * - ``realization``
        - ``int``
        - Realization number.
      * - ``resolution``
        - ``str``
        - DestinE resolution.
      * - ``stattype``
        - ``str``
        - Statistical processing, as one or more short codes (only supported values are
          accepted).
      * - ``step``
        - ``int`` or ``str``
        - Forecast step. An ``int`` is read as hours; a ``str`` can carry a unit suffix.
      * - ``stream``
        - ``str``
        - MARS stream. Used for ensemble, long-range, satellite, synoptic and
          reference-time settings.
      * - ``system``
        - ``int``
        - System number (long-range / seasonal).
      * - ``time``
        - ``int`` or ``str``
        - Reference time: ``HHMM``, or ``HH:MM`` as a string.
      * - ``timespan``
        - ``int`` or ``str``
        - Length of the statistics window: a number of hours, or one of ``none``, ``fs``,
          ``fromstart``, ``from-start``.
      * - ``type``
        - ``str``
        - MARS type. Decides whether the product is an ensemble, derived, probability,
          quantile, cluster, model-error or reference-period product.
      * - ``wavelength``
        - ``float``
        - Wavelength in nm, converted to metres (composition / optical products).
      * - ``year``
        - ``int`` or ``str``
        - Year.

MISC dictionary
~~~~~~~~~~~~~~~

.. collapse:: Show the MISC dictionary keys

   .. list-table::
      :header-rows: 1
      :widths: 30 15 55

      * - Key
        - Type
        - Description
      * - ``bitmapPresent``
        - ``bool``
        - Build a bitmap from missing values. Optional, defaults to ``False``.
      * - ``missingValue``
        - ``float``
        - Value that marks a missing point when ``bitmapPresent`` is ``True``. Defaults to
          the largest double-precision value (``sys.float_info.max``).
      * - ``scaleValuesBy``
        - ``float``
        - Multiply the values by this factor before packing (optional).
      * - ``offsetValuesBy``
        - ``float``
        - Add this offset to the values before packing (optional).
      * - ``bitsPerValue``
        - ``int``
        - Packing precision. Overrides the default worked out from ``param`` and
          ``levtype``.
      * - ``subSetTruncation``
        - ``int``
        - Spectral subset truncation. Overrides the default worked out from ``grid``.
      * - ``tablesVersion``
        - ``int``
        - GRIB master tables version. Overrides the latest version ecCodes supports.
      * - ``subCentre``
        - ``int``
        - Originating sub-centre. Optional, defaults to ``0``.
      * - ``shapeOfTheEarth``
        - ``int``
        - GRIB shape of the Earth (Code Table 3.2).
      * - ``generatingProcessIdentifier``
        - ``int``
        - GRIB ``generatingProcessIdentifier``, passed through unchanged (optional).
      * - ``typeOfProcessedData``
        - ``int`` or ``str``
        - Overrides the value worked out from MARS (Code Table 4.10). Give the code
          number or its name.
      * - ``typeOfEnsembleForecast``
        - ``int``
        - Type of ensemble forecast (Code Table 4.6).
      * - ``numberOfForecastsInEnsemble``
        - ``int``
        - Ensemble size. Required for ensemble products; MARS ``number`` is checked
          against it.
      * - ``derivedForecast``
        - ``int``
        - Type of derived forecast (Code Table 4.7).
      * - ``forecastProbabilityNumber``
        - ``int``
        - Probability index (optional).
      * - ``totalNumberOfForecastProbabilities``
        - ``int``
        - Total number of probabilities (optional).
      * - ``timeIncrementInSeconds``
        - ``int`` or ``str``
        - Spacing in seconds between the samples a statistic is computed from. ``0`` or
          absent means not set; negative values are rejected.
      * - ``lengthOfTimeWindow``
        - ``int``
        - Length of the analysis time window, in hours (converted to seconds).
      * - ``totalNumberOfIterations``
        - ``int``
        - Total number of iterations.
      * - ``modelErrorType``
        - ``int``
        - Model-error type.
      * - ``numberOfComponents``
        - ``int``
        - Model-error ensemble size.
      * - ``numberOfFourierCoefficients``
        - ``int``
        - Total number of Fourier coefficients (model-error products).
      * - ``satelliteSeries``
        - ``int``
        - Satellite series.
      * - ``scaledValueOfCentralWaveNumber``
        - ``int``
        - Central wave number, scaled value (satellite).
      * - ``scaleFactorOfCentralWaveNumber``
        - ``int``
        - Central wave number, scale factor (satellite).
      * - ``pv``
        - ``list[float]``
        - Full vertical-coordinate (PV) array for hybrid levels. Cannot be combined with
          ``pvSize``.
      * - ``pvSize``
        - ``int``
        - Size of a built-in PV table to use. If neither ``pv`` nor ``pvSize`` is given,
          the 137-level table is used.
      * - ``numberOfFrequencies``
        - ``int``
        - GRIB ``numberOfFrequencies``.
      * - ``waveFrequencies``
        - ``list[float]``
        - Explicit wave frequency grid, in Hz.
      * - ``numberOfWaveFrequencies``
        - ``int``
        - Number of wave frequencies, used to rebuild the grid when ``waveFrequencies``
          is absent.
      * - ``indexOfReferenceWaveFrequency``
        - ``int``
        - 1-based index of the reference frequency (used to rebuild the grid).
      * - ``referenceWaveFrequency``
        - ``float``
        - Reference frequency in Hz (used to rebuild the grid).
      * - ``waveFrequencySpacingRatio``
        - ``float``
        - Ratio between neighbouring frequencies (used to rebuild the grid).
      * - ``scaleFactorOfWaveFrequencies``
        - ``int``
        - Scale factor for the encoded frequencies. Optional, defaults to ``6``.
      * - ``waveDirections``
        - ``list[float]``
        - Explicit wave direction grid, in radians.
      * - ``numberOfWaveDirections``
        - ``int``
        - Number of evenly spaced directions, used when ``waveDirections`` is absent.
      * - ``scaleFactorOfWaveDirections``
        - ``int``
        - Scale factor for the encoded directions (optional).
      * - ``iTmin``
        - ``int``
        - Minimum wave period index (optional).
      * - ``iTmax``
        - ``int``
        - Maximum wave period index (optional).
      * - ``yearOfStartOfReferencePeriod``
        - ``int``
        - Start of the reference period, year. Required if any start-of-reference-period
          key is given.
      * - ``monthOfStartOfReferencePeriod``
        - ``int``
        - Start of the reference period, month. Required with the year.
      * - ``dayOfStartOfReferencePeriod``
        - ``int``
        - Start of the reference period, day. Required with the year.
      * - ``hourOfStartOfReferencePeriod``
        - ``int``
        - Start of the reference period, hour. Optional, defaults to ``0``.
      * - ``minuteOfStartOfReferencePeriod``
        - ``int``
        - Start of the reference period, minute. Optional, defaults to ``0``.
      * - ``secondOfStartOfReferencePeriod``
        - ``int``
        - Start of the reference period, second. Optional, defaults to ``0``.
      * - ``numberOfReforecastYearsInModelClimate``
        - ``int``
        - Model climate: number of reforecast years. Give it together with
          ``numberOfDaysInClimateSamplingWindow``, or leave out both.
      * - ``numberOfDaysInClimateSamplingWindow``
        - ``int``
        - Model climate: sampling window, in days.
      * - ``sampleSizeOfModelClimate``
        - ``int``
        - Model climate: sample size.
      * - ``clusteringStartTimeStep``
        - ``int``
        - Cluster products: first time step used for clustering.
      * - ``clusteringEndTimeStep``
        - ``int``
        - Cluster products: last time step used for clustering.
      * - ``representativeMember``
        - ``int``
        - Cluster products: the representative ensemble member.
      * - ``climatologicalRegime``
        - ``int``
        - Cluster products: climatological regime.
      * - ``NL``
        - ``int``
        - Cluster products: GRIB key ``NL``.
      * - ``totalNumberOfClusters``
        - ``int``
        - Cluster products: number of clusters.
      * - ``numberOfForecastsInTheCluster``
        - ``int``
        - Cluster products: number of members in this cluster.
      * - ``ensembleForecastNumbers``
        - ``list[int]``
        - Cluster products: the members of this cluster.

.. _PyMetkit_Encoder_Examples:

Examples
--------

Each example encodes one product with constant values on the N80 reduced Gaussian grid
(35718 points).

.. collapse:: 2 m temperature from the deterministic forecast at step 42.

   .. code-block:: python

      from pymetkit.encoder.mars2grib import Mars2Grib

      encoder = Mars2Grib()

      mars = {
          "expver": "0001",
          "date": "2026-12-01",
          "time": "00:00",
          "class": "od",
          "stream": "oper",
          "type": "fc",
          "param": 167,  # 2t
          "levtype": "sfc",
          "step": 42,
          "grid": "N80",
          "packing": "ccsds"
      }

      misc = {
          "generatingProcessIdentifier": 2,  # CY50r2
      }

      vals = [237.15] * 35718

      grib = encoder.encode(vals, mars, misc)

      with open("2t.grib", "wb") as f:
          f.write(grib)

.. collapse:: 10 m wind speed from the deterministic forecast at step 42.

   .. code-block:: python

      from pymetkit.encoder.mars2grib import Mars2Grib

      encoder = Mars2Grib()

      mars = {
          "expver": "0001",
          "date": "2026-12-01",
          "time": "00:00",
          "class": "od",
          "stream": "oper",
          "type": "fc",
          "param": 207,  # 10si
          "levtype": "sfc",
          "step": 42,
          "grid": "N80",
          "packing": "ccsds"
      }

      misc = {
          "generatingProcessIdentifier": 2,  # CY50r2
      }

      vals = [5.5] * 35718

      grib = encoder.encode(vals, mars, misc)

      with open("10si.grib", "wb") as f:
          f.write(grib)

.. collapse:: Relative humidity at 850 hPa from the deterministic forecast at step 42.

   .. code-block:: python

      from pymetkit.encoder.mars2grib import Mars2Grib

      encoder = Mars2Grib()

      mars = {
          "expver": "0001",
          "date": "2026-12-01",
          "time": "00:00",
          "class": "od",
          "stream": "oper",
          "type": "fc",
          "param": 157,  # r
          "levtype": "pl",
          "levelist": 850,  # hPa
          "step": 42,
          "grid": "N80",
          "packing": "ccsds"
      }

      misc = {
          "generatingProcessIdentifier": 2,  # CY50r2
      }

      vals = [75.0] * 35718

      grib = encoder.encode(vals, mars, misc)

      with open("r_850.grib", "wb") as f:
          f.write(grib)

.. collapse:: 2 m temperature averaged over the 24 hours up to step 48 of the deterministic forecast.

   .. code-block:: python

      from pymetkit.encoder.mars2grib import Mars2Grib

      encoder = Mars2Grib()

      mars = {
          "expver": "0001",
          "date": "2026-12-01",
          "time": "00:00",
          "class": "od",
          "stream": "oper",
          "type": "fc",
          "param": 228004,  # avg_2t
          "levtype": "sfc",
          "step": 48,
          "timespan": "24h",
          "grid": "N80",
          "packing": "ccsds"
      }

      misc = {
          "generatingProcessIdentifier": 2,  # CY50r2
          "timeIncrementInSeconds": 3600,  # average of hourly values
      }

      vals = [237.15] * 35718

      grib = encoder.encode(vals, mars, misc)

      with open("avg_2t.grib", "wb") as f:
          f.write(grib)

.. collapse:: 2 m temperature from ensemble member 7 at step 42.

   .. code-block:: python

      from pymetkit.encoder.mars2grib import Mars2Grib

      encoder = Mars2Grib()

      mars = {
          "expver": "0001",
          "date": "2026-12-01",
          "time": "00:00",
          "class": "od",
          "stream": "enfo",
          "type": "fc",
          "number": 7,  # ensemble member
          "param": 167,  # 2t
          "levtype": "sfc",
          "step": 42,
          "grid": "N80",
          "packing": "ccsds"
      }

      misc = {
          "generatingProcessIdentifier": 2,  # CY50r2
          "numberOfForecastsInEnsemble": 51,
      }

      vals = [237.15] * 35718

      grib = encoder.encode(vals, mars, misc)

      with open("2t_member_7.grib", "wb") as f:
          f.write(grib)

.. collapse:: Ensemble mean of 2 m temperature at step 42.

   .. code-block:: python

      from pymetkit.encoder.mars2grib import Mars2Grib

      encoder = Mars2Grib()

      mars = {
          "expver": "0001",
          "date": "2026-12-01",
          "time": "00:00",
          "class": "od",
          "stream": "enfo",
          "type": "em",  # ensemble mean
          "param": 167,  # 2t
          "levtype": "sfc",
          "step": 42,
          "grid": "N80",
          "packing": "ccsds"
      }

      misc = {
          "generatingProcessIdentifier": 2,  # CY50r2
          "numberOfForecastsInEnsemble": 51,
      }

      vals = [237.15] * 35718

      grib = encoder.encode(vals, mars, misc)

      with open("2t_ensemble_mean.grib", "wb") as f:
          f.write(grib)

.. collapse:: Total column of carbon dioxide from the CAMS atmospheric composition forecast at step 42.

   .. code-block:: python

      from pymetkit.encoder.mars2grib import Mars2Grib

      encoder = Mars2Grib()

      mars = {
          "expver": "0001",
          "date": "2026-12-01",
          "time": "00:00",
          "class": "mc",
          "stream": "oper",
          "type": "fc",
          "param": 401000,  # total column vertically-integrated mass density
          "chem": 25,  # carbon dioxide
          "levtype": "sfc",
          "step": 42,
          "grid": "N80",
          "packing": "ccsds"
      }

      misc = {
          "generatingProcessIdentifier": 2,  # CY50r2
      }

      vals = [0.006] * 35718

      grib = encoder.encode(vals, mars, misc)

      with open("tc_co2.grib", "wb") as f:
          f.write(grib)
