export declare class Example {
  name?: string;
  i32?: number;
  i64?: bigint;
  ui32?: number;
  ui64?: bigint;
  fi32?: number;
  fi64?: bigint;
  sfi32?: number;
  sfi64?: bigint;
  f32?: number;
  f64?: number;
  b?: boolean;
  bin?: Uint8Array;
  // tags: string[];
  // constructor(name: string, id: number, tags: string[]);
  constructor(
    name?: string,
    i32?: number,
    i64?: bigint,
    ui32?: number,
    ui64?: bigint,
    fi32?: number,
    fi64?: bigint,
    sfi32?: number,
    sfi64?: bigint,
    f32?: number,
    f64?: number,
    b?: boolean,
    bin?: Uint8Array);
  toBinary: () => Uint8Array;
  static fromBinary: (data: Uint8Array) => Example;
}
